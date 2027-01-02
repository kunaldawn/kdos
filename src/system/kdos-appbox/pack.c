/*
 * ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   KD's Homebrew Linux Distro
 * ---------------------------------
 *
 * The pack lane: talking to kdos-packd, and running a box out of packs
 * instead of out of an image.
 *
 * ONE BOX PER APPLICATION, and this is the decision the rest of the file
 * follows from. The alternative — one box composing every installed app pack —
 * hits two walls at once. Adding a pack to a running box is not a thing
 * overlayfs can do, so installing an application would mean restarting a
 * container that other applications are running in; and a hundred lowerdirs
 * do not fit in the 4096 bytes mount(2) gives its option string. Per app, a
 * stack is three or four layers, installing one application disturbs nothing
 * else, and the pages of a shared runtime are shared between boxes because
 * the packs are mounted once.
 *
 * THE COST, STATED: one conmon per RUNNING application rather than one for all
 * of them. Two megabytes each, and only for applications that are open.
 *
 * WHAT THE BOX IS: `podman create --rootfs <merged>` over the overlay
 * kdos-packd composed, with the flag set distrobox uses for the same job —
 * keep-id so $HOME's files belong to somebody inside as well as outside,
 * host ipc and net unless the profile says otherwise, /tmp shared — and two
 * things distrobox does not do: the box has a PID namespace of its own unless
 * the profile says `processes = shared`, and its /run/user/<uid> is its own
 * private runtime directory (rundir.c), which holds its tagged Wayland
 * socket, its proxied bus and the audio sockets, and never the session's
 * Wayland socket ($WAYLAND_DISPLAY, KWin's `wayland-1`) or `bus`. A store box
 * is the same create over the image this machine built for it instead of a
 * composed root.
 *
 * KEEP-ID, AND PACKS THEREFORE PRESENT AS THE USER RATHER THAN AS ROOT. Both
 * routes were measured over a real three-pack stack:
 *
 *   no keep-id      container uid 0 IS host uid 1000, so /usr reads root:root
 *                   and $HOME's files read as root — tidy, and the box runs
 *                   everything as root
 *   --userns keep-id  container uid 1000 is host uid 1000, so /usr reads as
 *                   the user and the box runs as a real non-root account
 *
 * The second is taken because applications refuse to run as root and there is
 * no way to argue with them, which is also why distrobox chose it. The
 * ownership is cosmetic — the mode bits decide access, and packs are mounted
 * nosuid so ownership grants nothing either way.
 *
 * Building packs at uid 0 is not the third option it looks like: rootless
 * podman cannot map host root at all, so those files come back as the overflow
 * uid. Building them at the machine's first subuid WOULD present as root and
 * would tie every pack to one machine's subuid allocation.
 */

#include "kdos-appbox.h"

#include <errno.h>
#include <pwd.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <sys/un.h>
#include <unistd.h>

#define PACKD_SOCKET "/run/kdos-packd.sock"

static const char *packd_socket(void)
{
	const char *p = getenv("KDOS_PACKD_SOCKET");
	return p && *p ? p : PACKD_SOCKET;
}

const char *pack_store(void)
{
	const char *p = getenv("KDOS_PACK_STORE");
	return p && *p ? p : "/var/lib/kdos/packs";
}

/* Where udisks mounts removable media, /run/media/<user>/<label>, bound into
 * a box at that path; $KDOS_RUN_MEDIA names another source, for a test. */
#define RUN_MEDIA "/run/media"

static const char *run_media(void)
{
	const char *p = getenv("KDOS_RUN_MEDIA");
	return p && *p ? p : RUN_MEDIA;
}

/*
 * WHY THE LAST CREATE OR START FAILED. podman's own sentence is the only
 * diagnosis there is, and kb_run sends a child's stderr to /dev/null, so
 * podman runs here with its stderr captured, its last line is printed and
 * kept, and a launch hands it to the notification that said the app was
 * starting — and `kdos-box start` to the Boxes page, which prints what follows
 * "did not start:".
 */
static char g_box_err[512];

const char *pack_box_error(void)
{
	return g_box_err[0] ? g_box_err : "podman gave no reason";
}

void pack_box_set_error(const char *fmt, ...)
{
	va_list ap;

	va_start(ap, fmt);
	vsnprintf(g_box_err, sizeof(g_box_err), fmt, ap);
	va_end(ap);
}

int podman_run_reason(const KbArgv *a, const char *box)
{
	int rc = run_last_line(a, g_box_err, sizeof(g_box_err));

	if (rc != 0)
		kb_warn("%s: %s", box, g_box_err);
	return rc;
}

/*
 * One request, one reply, one connection — the protocol kdos-powerd and
 * kdos-energyd use too. Returns 0 when the daemon answered
 * `ok`, 1 when it answered `err`, and -1 when there is no daemon there, and
 * the caller must tell those apart: "the pack lane is not running" and "this
 * pack cannot be mounted" send a person to different places.
 */
int packd_ask(const char *req, char *out, size_t n)
{
	int fd;
	struct sockaddr_un addr = { .sun_family = AF_UNIX };
	KbBuf b = {0};
	char buf[4096];
	ssize_t got;
	int rc;

	if (out && n)
		out[0] = 0;
	fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
	if (fd < 0)
		return -1;
	snprintf(addr.sun_path, sizeof(addr.sun_path), "%s", packd_socket());
	if (connect(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
		close(fd);
		return -1;
	}
	dprintf(fd, "%s\n", req);
	while ((got = read(fd, buf, sizeof(buf))) > 0)
		kb_buf_add(&b, buf, (size_t)got);
	close(fd);
	if (!b.p) {
		kb_buf_free(&b);
		return -1;
	}

	/* `ok` and `err` are the LAST line; a listing comes before it. */
	{
		char *last = b.p;
		char *p = b.p;
		size_t i;
		for (i = 0; i < b.n; i++)
			if (b.p[i] == '\n' && i + 1 < b.n)
				last = b.p + i + 1;
		(void)p;
		if (!strncmp(last, "ok", 2)) {
			rc = 0;
			if (out && n) {
				const char *v = last[2] == ' ' ? last + 3 : "";
				kb_strlcpy(out, v, n);
				out[strcspn(out, "\r\n")] = 0;
			}
			/* A listing reply: hand back everything BEFORE the ok,
			 * because that is the answer and `ok` is only the
			 * punctuation. */
			if (out && n && last != b.p && !out[0]) {
				size_t pre = (size_t)(last - b.p);
				if (pre >= n)
					pre = n - 1;
				memcpy(out, b.p, pre);
				out[pre] = 0;
			}
		} else if (!strncmp(last, "err", 3)) {
			rc = 1;
			if (out && n) {
				kb_strlcpy(out, last[3] == ' ' ? last + 4 : last, n);
				out[strcspn(out, "\r\n")] = 0;
			}
		} else {
			rc = -1;
			if (out && n)
				kb_strlcpy(out, b.p, n);
		}
	}
	kb_buf_free(&b);
	return rc;
}

/* Every pack the daemon knows, one `id\tversion\tkind\tstate\tsize\torigin`
 * line each. */
char *pack_list(void)
{
	char *buf = kb_calloc(1, 1 << 16);

	if (packd_ask("list", buf, 1 << 16) != 0) {
		free(buf);
		return NULL;
	}
	return buf;
}

/*
 * Every `env =` line the pack's own stack declares, walked from the app
 * outwards along `requires`.
 *
 * THE NEAREST PACK WINS, which is what makes an override possible: an
 * application that needs a different platform theme from the runtime under it
 * says so in its own metadata and is not argued with. Collected by NAME, so a
 * value from further out is dropped rather than appended — two assignments to
 * one variable in an exec environment is a coin toss.
 *
 * This replaces the image-label question for pack boxes, and it has to: a pack
 * box is `podman --rootfs`, so `podman image inspect` has no image to inspect
 * and answers no to every label.
 */
int pack_env(const char *id, char out[][256], int max)
{
	char todo[8][128];
	int ntodo = 0, n = 0, i;

	kb_strlcpy(todo[ntodo++], id, sizeof(todo[0]));
	for (i = 0; i < ntodo && i < 8; i++) {
		char info[8192], req[256];
		char *line, *save;

		/* The precision is the element bound: with a variable index
		 * the compiler reads todo[i] as the whole 2-D array. */
		snprintf(req, sizeof(req), "info %.*s",
			 (int)sizeof(todo[0]) - 1, todo[i]);
		if (packd_ask(req, info, sizeof(info)) != 0)
			continue;
		for (line = strtok_r(info, "\n", &save); line;
		     line = strtok_r(NULL, "\n", &save)) {
			char *eq = strchr(line, '=');
			const char *val;

			if (!eq)
				continue;
			val = eq + 1;
			while (*val == ' ')
				val++;
			if (!strncmp(line, "env ", 4) || !strncmp(line, "env=", 4)) {
				const char *name_end = strchr(val, '=');
				size_t len;
				int dup = 0;

				if (!name_end)
					continue;
				len = (size_t)(name_end - val) + 1;
				for (int k = 0; k < n; k++)
					if (!strncmp(out[k], val, len)) {
						dup = 1;
						break;
					}
				if (!dup && n < max)
					kb_strlcpy(out[n++], val, 256);
			} else if (!strncmp(line, "requires", 8) && ntodo < 8) {
				char name[128];
				size_t j = 0;

				while (val[j] && val[j] != ' ' && j + 1 < sizeof(name)) {
					name[j] = val[j];
					j++;
				}
				name[j] = '\0';
				if (name[0])
					kb_strlcpy(todo[ntodo++], name,
						   sizeof(todo[0]));
			}
		}
	}
	return n;
}

/* Ask the daemon for a root filesystem. The client names an id; the daemon
 * decides the stack, the mount points and where the upper goes. */
int pack_compose(const char *box, const char *id, char *merged, size_t n)
{
	/* Sized so the request provably fits whatever either caller hands it:
	 * an id comes from a profile's `base` field and a box name from a
	 * path, and a buffer that merely looks big enough is the truncation
	 * this file has to be free of — the daemon parses one line. */
	char req[MAX_LINE];

	snprintf(req, sizeof(req), "compose %s %s", box, id);
	return packd_ask(req, merged, n);
}

int pack_decompose(const char *box)
{
	char req[256], msg[512];

	snprintf(req, sizeof(req), "decompose %s", box);
	return packd_ask(req, msg, sizeof(msg));
}

/*
 * A PACK BOX THAT IS DOWN HOLDS NO STACK. Its overlay is released when it
 * stops, so an install, a `rollback` or a `remove` of a pack under it is
 * accepted once nothing runs on it, and its next start composes the packs
 * installed then rather than starting over the stack it was stopped on. Only
 * a box that is neither running nor stopping is released: the overlay is
 * the root of the one that is.
 */
void pack_box_release(const char *box)
{
	char state[64];
	Profile p;

	profile_load(&p, box);
	if (strncmp(p.base, "pack:", 5))
		return;
	box_state(box, state, sizeof(state));
	if (!strcmp(state, "running") || !strcmp(state, "stopping"))
		return;
	pack_decompose(box);
}

/*
 * `podman create --rootfs`, with the flags distrobox passes for the same job.
 * Each group is here because something breaks without it:
 *
 *   keep-id            $HOME is the host's and its files are uid 1000; without
 *                      it the container user is a subuid and cannot read them
 *   host ipc/net/pid   unless the profile says otherwise: the abstract
 *                      sockets and shared memory a desktop application
 *                      expects are the host's; private ipc has a /dev/shm
 *                      of its own
 *   /run/user/<uid>    the box's PRIVATE runtime directory, never the
 *                      session's: what is in it is what the box can reach,
 *                      and the session's Wayland socket and `bus` are not
 *                      in it
 *   /tmp shared        GTK's lock files and a dozen programs' scratch are
 *                      there, and /tmp must be 1777 on the host or every GTK
 *                      app fails to make its lock file; a sealed box's is
 *                      its own (below)
 *   /dev and /sys      a GPU, a camera and an audio device are all in there,
 *                      and with private devices `gpu` binds /dev/dri back alone
 *   devpts on /dev/pts a pty instance of the box's own over the shared /dev:
 *                      the host's devpts belongs to the host's user namespace,
 *                      so crun cannot chown a pty there to the exec user and
 *                      every `--tty` exec (a shim typed at a prompt, `kdos-box
 *                      enter`) dies on `chown /dev/pts/N: Operation not
 *                      permitted`
 *   the box profiles   bound READ-ONLY over the shared home, because KWin
 *                      reads a box's `grant` there: a box that could write its
 *                      own profile would grant itself the desktop
 *   label/apparmor off the host runs neither, and a profile that is not loaded
 *                      is a denial rather than a policy
 *   tmpfs on /run      a pack is read-only, and /run must be writable
 *
 * `merged` NULL makes a store box: the image `p->image` is the root, and the
 * container keeps its own writes. `extra` is appended before the root.
 *
 * A SEALED BOX (a throwaway one) shares no /tmp: everything the host keeps
 * there would sit beside the one file it was given. Its /tmp is a tmpfs of
 * its own, 1777 like the host's so GTK can make its lock file, and only the
 * X11 socket directory is bound in from the host's, read-only, when the box
 * is handed the display.
 */
int pack_box_create(const Profile *p, const char *merged,
		    const char *const *extra, int nextra, int sealed)
{
	KbArgv a = {0};
	struct passwd *pw = getpwuid(getuid());
	char hostname[128] = "kdos";
	char pdir[MAX_LINE], cgparent[1024], digest[PROFILE_DIGEST_MAX];
	const char *home = kb_home_dir();
	int pack = merged != NULL;

	if (box_private_dir(p->name, pdir, sizeof(pdir)) != 0) {
		kb_warn("%s: the box name is too long for a socket path under %s",
			p->name, box_rundir());
		return 1;
	}

	kb_argv_add(&a, "podman");
	kb_argv_add(&a, "create");
	kb_argv_add(&a, "--name");
	kb_argv_add(&a, p->name);
	/*
	 * WHAT IT WRITES. `:O` lays a throwaway overlay over the composed root,
	 * which podman destroys when the container stops, and `--rm` removes
	 * the container itself at its exit — together `ephemeral`; `:O` alone,
	 * the container kept and its writes not, is `frozen`. A store box has no
	 * root to lay one over, so it can only be removed.
	 */
	if (p->persist == PERSIST_EPHEMERAL)
		kb_argv_add(&a, "--rm");
	/*
	 * THE CGROUP IS A SCOPE IN THIS LOGIN'S DELEGATED SUBTREE, for a pack
	 * box only: it keeps nothing in its container, so a start makes it
	 * again when the session that held its scope is gone or is another
	 * login's (box_scope_verdict), and a store box, whose writes ARE its
	 * container, would be a box that can never start again.
	 */
	if (pack && box_cgroup_parent(p->name, cgparent, sizeof(cgparent))) {
		kb_argv_add(&a, "--cgroup-parent");
		kb_argv_add(&a, cgparent);
	}

	/*
	 * THE BOX ANSWERS TO THE HOST'S OWN NAME. KWin puts an X11 window's
	 * client machine in its title whenever it differs from the machine's
	 * own, so a box named anything else ends every Xwayland window's title
	 * in `<@name>`. The box is told apart by its container name and label,
	 * never by this. It is a create-time property: a container keeps the
	 * name it was made with until it is made again.
	 */
	gethostname(hostname, sizeof(hostname) - 1);
	kb_argv_addf(&a, "--hostname=%s", hostname);
	kb_argv_add(&a, "--label");
	kb_argv_add(&a, "manager=kdos-box");
	/* What the container is made from, for profile_print to compare. */
	profile_create_digest(p, digest, sizeof(digest));
	kb_argv_addf(&a, "--label=" BOX_PROFILE_LABEL "=%s", digest);
	if (box_make_token[0])
		kb_argv_addf(&a, "--label=" BOX_MAKE_LABEL "=%s", box_make_token);
	kb_argv_add(&a, "--security-opt");
	kb_argv_add(&a, "label=disable");
	kb_argv_add(&a, "--security-opt");
	kb_argv_add(&a, "apparmor=unconfined");
	kb_argv_add(&a, "--user");
	kb_argv_add(&a, "root:root");
	kb_argv_add(&a, "--userns");
	kb_argv_add(&a, "keep-id");
	kb_argv_add(&a, "--annotation");
	kb_argv_add(&a, "run.oci.keep_original_groups=1");
	kb_argv_add(&a, "--ulimit");
	kb_argv_add(&a, "host");

	/* The profile's namespaces, the 1:1 mapping the Profile struct exists
	 * to keep: a key that cannot be enforced is not offered, and each of
	 * these is exactly one podman flag. */
	/*
	 * THREE NETWORK STATES AND `netnone` IS CHECKED FIRST, because it is
	 * the only one a person asks for to take something away: a box that
	 * asked for no network and was given the rootless default is a box
	 * whose profile says one thing and whose traffic does another.
	 * Neither flag means podman's own rootless default, which is the
	 * private namespace `netns` asks for.
	 */
	if (p->netnone) {
		kb_argv_add(&a, "--network");
		kb_argv_add(&a, "none");
	} else if (!p->netns) {
		kb_argv_add(&a, "--network");
		kb_argv_add(&a, "host");
	}
	if (!p->ipc) {
		kb_argv_add(&a, "--ipc");
		kb_argv_add(&a, "host");
	}
	/*
	 * A PID NAMESPACE OF ITS OWN COMES WITH THE RIGHT TO CHOOSE A PID IN
	 * IT. Each launch runs kdos-boxinit --launch as the box's root, which
	 * makes the application's process with clone3() and set_tid at one of
	 * the box's tray pids (box_tray_pid). The kernel lets only a holder of
	 * CAP_CHECKPOINT_RESTORE in the user namespace that owns the PID
	 * namespace name a pid, so the box's root gets it, and the launch drops
	 * it from the application's bounding set. podman's own seccomp profile
	 * lets clone3 through; one that answers it with ENOSYS, as Docker's
	 * does, leaves every launch at whatever pid comes next and its tray
	 * icon's bus name refused.
	 */
	if (!profile_private_pids(p)) {
		kb_argv_add(&a, "--pid");
		kb_argv_add(&a, "host");
	} else {
		kb_argv_add(&a, "--cap-add=CAP_CHECKPOINT_RESTORE");
	}
	if (p->pids > 0)
		kb_argv_addf(&a, "--pids-limit=%d", p->pids);
	else
		kb_argv_add(&a, "--pids-limit=-1");
	if (p->memory[0]) {
		kb_argv_add(&a, "--memory");
		kb_argv_add(&a, p->memory);
	}
	if (p->cpus[0]) {
		kb_argv_add(&a, "--cpus");
		kb_argv_add(&a, p->cpus);
	}

	kb_argv_add(&a, "--mount");
	kb_argv_add(&a, "type=tmpfs,destination=/run");
	kb_argv_add(&a, "--mount");
	kb_argv_add(&a, "type=tmpfs,destination=/run/lock");

	/*
	 * EVERY VOLUME IS FORMATTED INTO THE ARGV, NOT THROUGH ONE BUFFER.
	 * `kb_argv_add` STORES THE POINTER — it does not copy — so `--volume`
	 * arguments built in one reused stack buffer would all point at the
	 * same bytes and podman would receive the LAST value for each of them:
	 * $HOME, /tmp, /dev and /sys silently unshared. A boxed app then has
	 * no home — it reads no gtk.css, no icon theme, no kdeglobals — and
	 * the whole "alien apps are themed through $HOME" arrangement is inert
	 * with nothing reporting a fault.
	 */
	if (!sealed) {
		kb_argv_add(&a, "--volume");
		kb_argv_add(&a, "/tmp:/tmp:rslave");
	} else {
		kb_argv_add(&a, "--mount");
		kb_argv_add(&a, "type=tmpfs,destination=/tmp,tmpfs-mode=1777");
		if (kb_is_dir("/tmp/.X11-unix") &&
		    profile_x11(p)) {
			kb_argv_add(&a, "--volume");
			kb_argv_add(&a, "/tmp/.X11-unix:/tmp/.X11-unix:ro");
		}
	}

	/*
	 * A PRIVATE HOME IS BOUND AT THE USER'S OWN HOME PATH, because that is
	 * the $HOME and the working directory every launch hands the box; bound
	 * anywhere else, `podman exec --workdir` names a directory the box does
	 * not have and nothing starts. It is the `home` directory inside the
	 * box's layer directory, never the layer directory itself, which also
	 * holds kdos-packd's upper and work directories.
	 *
	 * A SHARED HOME HAS THE BOX'S OWN ~/.local/bin OVER IT, the `bin`
	 * directory in the same layer directory. The host's ~/.local/bin holds
	 * the store's shims, links to /usr/local/bin/kdos-appbox, which the box
	 * does not have. A boxed program that writes its own command there
	 * follows the link into the box's root-owned /usr/local/bin and fails
	 * with EACCES (Logseq installs its CLI at ~/.local/bin/logseq at every
	 * start, and opens on that error), and one that writes where no shim
	 * stands puts a command that runs only inside the box onto the host's
	 * PATH, ahead of /usr/bin. The host directory is made here, as the
	 * user: a mount point the engine made would belong to the box's root,
	 * a subordinate uid, and no shim could be written into it again.
	 */
	if (p->privhome) {
		char *h = profile_home(p->name);
		char *ph = kb_path_join(h, "home");
		int bad = kb_mkdir_p(ph) != 0;

		if (bad)
			pack_box_set_error("its private home %s could not be made "
					   "(%s)", ph, strerror(errno));
		else {
			kb_argv_add(&a, "--volume");
			kb_argv_addf(&a, "%s:%s:rslave", ph, home);
		}
		free(ph);
		free(h);
		if (bad) {
			kb_warn("%s: %s", p->name, g_box_err);
			return 1;
		}
	} else {
		char *h = profile_home(p->name);
		char *bb = kb_path_join(h, "bin");
		char *lb = kb_path_join(home, ".local/bin");
		int bad = 0;

		/* NO BOX STARTS OVER THE HOST'S ~/.local/bin. A bin directory
		 * that cannot be made is a refusal, never a box made without
		 * it. */
		if (kb_mkdir_p(bb) != 0) {
			pack_box_set_error("its private ~/.local/bin %s could not "
					   "be made (%s)", bb, strerror(errno));
			bad = 1;
		} else if (kb_mkdir_p(lb) != 0) {
			pack_box_set_error("%s could not be made (%s)", lb,
					   strerror(errno));
			bad = 1;
		} else {
			kb_argv_add(&a, "--volume");
			kb_argv_addf(&a, "%s:%s:rslave", home, home);
			kb_argv_add(&a, "--volume");
			kb_argv_addf(&a, "%s:%s", bb, lb);
		}
		free(lb);
		free(bb);
		free(h);
		if (bad) {
			kb_warn("%s: %s", p->name, g_box_err);
			return 1;
		}
	}

	/*
	 * THE RENDER NODES ARE BOUND BY WHICHEVER BRANCH RUNS, and both
	 * branches are here because this is the lane every boxed application
	 * takes: a pack box is `podman --rootfs` and never sees box_create().
	 * A shared /dev carries /dev/dri with everything else; private devices
	 * are all of /dev or none of it, so `gpu = yes` binding the card back
	 * by itself is the only direction that key can be enforced in. Omit
	 * the second branch and `gpu` grants nothing on the lane that matters:
	 * no hardware GL, no VA-API decode and no Vulkan, whatever the
	 * profile says and whatever the compositor offers.
	 */
	if (!p->devsys) {
		kb_argv_add(&a, "--volume");
		kb_argv_add(&a, "/dev:/dev:rslave");
		kb_argv_add(&a, "--volume");
		kb_argv_add(&a, "/sys:/sys:rslave");
		kb_argv_add(&a, "--mount");
		kb_argv_add(&a, "type=devpts,destination=/dev/pts");
	} else if (p->gpu && kb_path_exists("/dev/dri")) {
		kb_argv_add(&a, "--volume");
		kb_argv_add(&a, "/dev/dri:/dev/dri");
	}
	/*
	 * THE PRIVATE RUNTIME DIRECTORY, AND NOTHING OF THE SESSION'S BESIDE IT.
	 *
	 * THE DOCUMENT PORTAL'S MOUNT IS NOT BOUND IN. xdg-document-portal
	 * mounts its FUSE filesystem without allow_other, so FUSE answers every
	 * uid but the user's with EPERM, and crun, which runs as the box's
	 * root — a subuid — stats each bind source before it starts the box: a
	 * box with that bind never starts (`crun: cannot stat self/fd/N:
	 * Permission denied`). A box reaches the portal over its filtered bus,
	 * and the portal hands a caller that is not a Flatpak real paths, so
	 * the bind would carry nothing a box uses.
	 */
	kb_argv_add(&a, "--volume");
	kb_argv_addf(&a, "%s:%s:rslave", pdir, box_inbox_rundir());
	if (!p->privhome) {
		char *pd = kb_path_join(home, ".config/kdos/boxes");

		if (kb_is_dir(pd)) {
			kb_argv_add(&a, "--volume");
			kb_argv_addf(&a, "%s:%s:ro", pd, pd);
		}
		free(pd);
	}
	/*
	 * /dev/shm FOLLOWS THE IPC KEY. Shared, it is the host's, as POSIX
	 * shared memory is part of what the host's IPC namespace shares. Private
	 * is podman's own tmpfs for the box, sized like the host's so a browser
	 * or an Electron application has the room its shared-memory buffers
	 * take; binding the host's in would hand a box that asked for private
	 * IPC (every throwaway) every segment and file the user's host
	 * programs keep there, read-write.
	 */
	if (!p->ipc) {
		kb_argv_add(&a, "--volume");
		kb_argv_add(&a, "/dev/shm:/dev/shm");
	} else {
		struct statvfs sv;
		unsigned long long kib = 65536;

		if (statvfs("/dev/shm", &sv) == 0 && sv.f_blocks)
			kib = (unsigned long long)sv.f_blocks * sv.f_frsize / 1024;
		kb_argv_addf(&a, "--shm-size=%lluk", kib);
	}
	/* The host's cups socket, so a boxed app's own print dialog works.
	 * A volume is a CREATE-time property and cannot be added later. */
	if (kb_path_exists("/run/cups/cups.sock")) {
		kb_argv_add(&a, "--volume");
		kb_argv_add(&a, "/run/cups:/run/cups");
	}

	/*
	 * REMOVABLE MEDIA AT THE HOST'S OWN PATH, FOR A SHARED HOME. The file
	 * dialog's portal hands a box the real path of a file on a USB stick or
	 * a second disk, /run/media/<user>/<label>/..., and udisks mounts each
	 * one after the box was made, so the directory is bound rslave: a mount
	 * reaches the box as it is made and leaves it when it is unmounted. The
	 * source is /run/media itself, never one stick's mount, because crun
	 * stats every bind source at each start and a box whose source is gone
	 * never starts again; this package's /etc/init.d/16_run-media.sh makes
	 * /run/media at every boot, before any login. A host without it binds
	 * nothing. A private home is a box kept
	 * away from the user's files, and gets none of them.
	 */
	if (!p->privhome && kb_is_dir(run_media())) {
		kb_argv_add(&a, "--volume");
		kb_argv_addf(&a, "%s:" RUN_MEDIA ":rslave", run_media());
	}

	/*
	 * A BOXGRAFT IS A SYMLINK INTO THE DAEMON'S MOUNT DIRECTORY, and the
	 * box shares the home the link sits in but not the directory it points
	 * at — measured: kicad's 3D models grafted under ~/.local/share/kdos
	 * and `No such file` inside the box. The mount tree is read-only,
	 * nosuid and (for data) noexec on the host, and it is the same path on
	 * both sides, so the links resolve. Only when it exists: an install
	 * that never mounted a pack has no directory to share.
	 */
	if (kb_path_exists("/var/lib/kdos/packs/mnt")) {
		kb_argv_add(&a, "--volume");
		kb_argv_add(&a, "/var/lib/kdos/packs/mnt:/var/lib/kdos/packs/mnt:ro,rslave");
	}

	/*
	 * KDOS's DISTRIBUTION DEFAULTS, read-only at the host's own path, so a
	 * KDE application in a box reads the same kdeglobals, fonts and kiosk
	 * keys as one on the host through the XDG_CONFIG_DIRS every launch
	 * sets (main.c). Without it a boxed Qt application finds only the
	 * user's file and Debian's /etc/xdg, and paints with Breeze's defaults.
	 */
	if (kb_is_dir(BOX_KDOS_XDG)) {
		kb_argv_add(&a, "--volume");
		kb_argv_add(&a, BOX_KDOS_XDG ":" BOX_KDOS_XDG ":ro");
	}
	/*
	 * THE HOST'S FONTS, read-only at the directory fontconfig reads for
	 * locally added fonts (BOX_HOST_FONTS). The names kdeglobals and the
	 * GTK settings give (the monospace face, colour emoji, a CJK face a
	 * language group installed) are then faces the box has; without them a
	 * boxed program falls back to its own few fonts and draws tofu for any
	 * script they lack. Bound at the host's path instead it would shadow
	 * the box's own /usr/share/fonts.
	 */
	if (kb_is_dir("/usr/share/fonts")) {
		kb_argv_add(&a, "--volume");
		kb_argv_add(&a, "/usr/share/fonts:" BOX_HOST_FONTS ":ro");
	}
	/*
	 * THE HOST'S GTK THEMES, read-only. Every launch names the session's
	 * in GTK_THEME, and GTK draws its own light default for a name it
	 * finds no theme under, which is every box whose packages hold no
	 * Breeze. All of them and not that one: Breeze's dark style sheet
	 * imports its sibling Breeze-Dark's.
	 */
	if (kb_is_dir("/usr/share/themes")) {
		kb_argv_add(&a, "--volume");
		kb_argv_add(&a, "/usr/share/themes:" BOX_HOST_THEMES ":ro");
	}

	/*
	 * THE ACCENTS' Qt 5 PALETTES, read-only at the host's own path. The
	 * home a box shares holds the qt5ct.conf `kdos theme` writes, which
	 * names its palette by that path, and a Qt 5 application whose row
	 * gives it qt5ct finds nothing there without this and paints in Qt's
	 * light one. A box with a private home reads the distribution's
	 * qt5ct.conf, from the directory bound above, and it names the same
	 * path.
	 */
	if (kb_is_dir(BOX_QT5CT_COLORS)) {
		kb_argv_add(&a, "--volume");
		kb_argv_add(&a, BOX_QT5CT_COLORS ":" BOX_QT5CT_COLORS ":ro");
	}

	/*
	 * kdos-boxinit is STATIC and is bind-mounted in from the host: the
	 * box's /usr is Debian's, and a musl-linked host binary would look for
	 * its loader there and not find it.
	 */
	kb_argv_add(&a, "--volume");
	kb_argv_add(&a, "/usr/libexec/kdos/kdos-boxinit:/usr/libexec/kdos-boxinit:ro");

	kb_argv_addf(&a, "--env=KDOS_BOX=%s", p->name);
	kb_argv_addf(&a, "--env=KDOS_BOX_USER=%s", pw ? pw->pw_name : "kdos");
	kb_argv_addf(&a, "--env=KDOS_BOX_UID=%u", (unsigned)getuid());
	kb_argv_addf(&a, "--env=KDOS_BOX_GID=%u", (unsigned)getgid());
	kb_argv_addf(&a, "--env=KDOS_BOX_HOME=%s", home);
	kb_argv_add(&a, "--env=container=podman");

	kb_argv_add(&a, "--entrypoint");
	kb_argv_add(&a, "/usr/libexec/kdos-boxinit");
	for (int i = 0; i < nextra; i++)
		kb_argv_add(&a, extra[i]);
	/*
	 * THE ROOTFS PATH IS THE LAST ARGUMENT, and it has to be.
	 * podman's `--rootfs` is a BOOLEAN — it says "the first positional is
	 * an exploded rootfs, not an image" — and `create` parses its flags
	 * NON-INTERSPERSED so that everything after that positional is the
	 * container's own command. A path passed early makes every later flag
	 * the command, and the box is created and then dies on
	 *
	 *   crun: executable file `--hostname=<host>` not found in $PATH
	 *
	 * which names a flag as if it were a program. `--entrypoint` supplies
	 * the command, so there is nothing to put after the path — or after
	 * the image, which takes the same place for a store box.
	 */
	if (pack) {
		kb_argv_add(&a, "--rootfs");
		if (p->persist == PERSIST_EPHEMERAL || p->persist == PERSIST_FROZEN)
			kb_argv_addf(&a, "%s:O", merged);
		else
			kb_argv_add(&a, merged);
	} else {
		kb_argv_add(&a, p->image);
	}

	kb_argv_end(&a);
	return podman_run_reason(&a, p->name);
}

/*
 * Whether the container has the mount its profile's home asks for: the box's
 * own `home` at $HOME for a private home, its own `bin` over ~/.local/bin for
 * a shared one. A container made while that directory could not be made has
 * neither, and runs over the host's ~/.local/bin.
 */
static int pack_box_home_bound(const char *box, const Profile *p)
{
	const char *home = kb_home_dir();
	char *h = profile_home(box);
	char *want = kb_path_join(h, p->privhome ? "home" : "bin");
	char *dest = p->privhome ? kb_strdup(home)
				 : kb_path_join(home, ".local/bin");
	char src[MAX_LINE];
	struct stat a, b;
	/* By inode as well as by name: the engine may record the source with
	 * a link in the path resolved. */
	int ok = box_mount_source(box, dest, src, sizeof(src)) == 1 &&
		 (!strcmp(src, want) ||
		  (stat(src, &a) == 0 && stat(want, &b) == 0 &&
		   a.st_dev == b.st_dev && a.st_ino == b.st_ino));

	free(dest);
	free(want);
	free(h);
	return ok;
}

/*
 * A CONTAINER THAT CAN NO LONGER BE WHAT ITS PROFILE ASKS FOR. A pack box
 * keeps nothing in its container — the writes are kdos-packd's upper — so one
 * created over the session's runtime directory, under a cgroup scope whose
 * login session has ended (which podman can never start again) or that is
 * another login's (which crun cannot move this login's process into), with
 * no scope where this login can give it one, or without its own home or
 * ~/.local/bin, is removed here and made again by the caller, which holds
 * the create lock: a start in another login could otherwise take the box
 * between the state read and the remove, and lose it to a `podman rm -f`.
 * The removed container's scope goes with it once it is empty
 * (box_scope_reap). Returns 1 when it removed the box, 0 when the container
 * is kept, and -1,
 * with the reason set, when the start must not go on (box_scope_verdict).
 * Only a box whose profile's base is
 * `pack:<id>` is a pack box here, the rule box_unstick keeps: a box with no
 * profile — a distrobox somebody made with `distrobox create` — shares the
 * session's runtime directory by design and keeps
 * everything installed in it inside its container, and a store box keeps its
 * writes there too, so neither is ever removed by a start or a launch.
 */
static int pack_box_outdated(const char *box, const Profile *p)
{
	KbArgv r = {0};
	const char *why;
	char cg[1024];
	int layout, stale, scope = 1, can = 0, verdict, old;

	if (strncmp(p->base, "pack:", 5))
		return 0;
	layout = box_layout_private(box);
	stale = layout == 0 ? 0 : box_cgroup_stale(box);
	if (layout != 0 && !stale)
		scope = box_cgroup_scope(box, cg, sizeof(cg));
	if (stale == 2 || scope == 0)
		can = box_cgroup_parent(box, cg, sizeof(cg));
	verdict = box_scope_verdict(stale, scope, can,
				    p->memory[0] || p->cpus[0] || p->pids > 0);
	if (layout == 0)
		why = "created over the session's runtime directory";
	else if (verdict < 0) {
		pack_box_set_error("its cgroup scope is another login's, and "
				   "this login has no cgroup of its own to "
				   "start a box with limits in: start it from "
				   "the login session that made it");
		kb_warn("%s: %s", box, g_box_err);
		return -1;
	} else if (verdict == 1)
		why = "its cgroup went with an ended login session";
	else if (verdict == 2)
		why = "its cgroup scope is another login's, which this login "
		      "cannot start it in";
	else if (verdict == 3)
		why = "created where no login could hold its scope";
	else if (layout > 0 && !pack_box_home_bound(box, p))
		why = p->privhome ? "created without its private home"
				  : "created over the host's ~/.local/bin";
	else
		return 0;
	tracef("%s: %s — making it again", box, why);
	old = box_cgroup_scope(box, cg, sizeof(cg)) == 1;
	kb_argv_add(&r, "podman");
	kb_argv_add(&r, "rm");
	kb_argv_add(&r, "-f");
	kb_argv_add(&r, "-t");
	kb_argv_add(&r, "0");
	kb_argv_add(&r, box);
	kb_argv_end(&r);
	if (kb_run(&r) != 0)
		return 0;
	if (old)
		box_scope_reap("/sys/fs/cgroup", cg, BOX_SCOPE_WAIT_MS);
	return 1;
}

/*
 * A KEPT BOX THE LAUNCH PATH MADE AGAIN is a box again: its profile loses
 * BOX_KEPT_MARK, and the window rules, which skip a kept profile with no
 * container, are written with it, so its first windows already wear its
 * accent.
 */
static void pack_box_unkeep(const Profile *p)
{
	if (!profile_is_kept(p->name))
		return;
	profile_save(p);
	box_rules_refresh();
}

/*
 * THE CREATE LOCK serializes every create and every remove-and-create, a
 * launch's against the login warmup's and one login's against another's
 * (both share the runtime directory): two creates racing produce one failure
 * and one container nobody expected, and a remove racing a start kills the
 * application the start just ran. An flock belongs to its open file
 * description, so a holder never takes it a second time.
 */
static int pack_create_lock(void)
{
	char *lockpath = kb_path_join(kb_runtime_dir(),
				      "kdos-appbox.create.lock");
	int fd = kb_lock_file(lockpath, 0);

	free(lockpath);
	return fd;
}

/*
 * A box whose state, read under the create lock, is running, stopping or
 * paused has live processes, some other start's or stop's, and is never
 * removed by this one.
 */
static int pack_box_settled(const char *box)
{
	char state[64];

	box_state(box, state, sizeof(state));
	return strcmp(state, "running") && strcmp(state, "stopping") &&
	       strcmp(state, "paused");
}

/* Create the box if it is missing. The caller holds the create lock. */
static int pack_box_make(const char *box, const char *id, const Profile *in)
{
	Profile p = *in;
	char merged[MAX_LINE];
	int rc;

	if (box_exists(box))		/* somebody else won the race */
		return 0;
	/* The private runtime directory is the source of a volume, and podman
	 * refuses to create a container over a source that is not there. */
	if (rundir_prepare(&p) != 0) {
		pack_box_set_error("its private runtime directory could not be "
				   "made");
		return 1;
	}

	/*
	 * A STORE BOX IS MADE AGAIN FROM ITS IMAGE. `base=image:kdos/<id>` is
	 * what `kdos app install` creates, over an image this machine built and
	 * still holds; a box whose container `kdos-box remove` took, the profile
	 * kept, is recreated over it with an empty writable layer, through the
	 * same create a pack box takes, so it gets its own runtime directory.
	 * The stuck-in-`stopping` recovery never removes one. Composing it from
	 * packs would look for a pack named after the box, and a store box
	 * would then come back only through another install. A box over
	 * somebody else's image is distrobox's, as `kdos-box create` made it.
	 */
	if (!strncmp(p.base, "image:", 6)) {
		kb_strlcpy(p.image, p.base + 6, sizeof(p.image));
		fprintf(stderr, "==> Recreating '%s' from %s...\n", box,
			p.image);
		rc = box_lane(&p) == BOX_LANE_STORE
			? pack_box_create(&p, NULL, NULL, 0, 0) : box_create(&p);
		if (rc == 0)
			pack_box_unkeep(&p);
		return rc;
	}

	rc = pack_compose(box, id, merged, sizeof(merged));
	if (rc != 0) {
		if (rc < 0)
			pack_box_set_error("kdos-packd is not running — no pack "
					   "can be mounted");
		else
			pack_box_set_error("%s: %s", id, merged);
		kb_warn("%s", g_box_err);
		return 1;
	}
	tracef("composed %s", merged);

	fprintf(stderr, "==> First launch: composing '%s' from packs...\n", box);
	/* RECORD WHAT THE BOX IS MADE OF. A box the launch path composed has
	 * no profile, so every reader that asks what its base is — `kdos-box
	 * list`, the Boxes settings page — falls back to podman's image and
	 * reports `localhost/kdos-appbox:latest` for a box with no image in it
	 * at all. The profile is the answer to that question and this is the
	 * only place that knows it. The base is set before the create, so the
	 * container's profile label carries it, and the profile is written
	 * only once the create has made a container: a launch that fails
	 * leaves no profile behind. */
	{
		int had = p.base[0] != 0;

		if (!had)
			snprintf(p.base, sizeof(p.base), "pack:%s", id);
		rc = pack_box_create(&p, merged, NULL, 0, 0);
		if (rc == 0 && !had)
			profile_save(&p);
		else if (rc == 0)
			pack_box_unkeep(&p);
	}
	if (rc != 0)
		pack_decompose(box);
	return rc;
}

/*
 * Create the box if it is missing, or remove and create it again when its
 * container is out of date (pack_box_outdated), under the create lock. A
 * running box is left alone before the lock is taken, the common case of a
 * launch into a box that is up.
 */
int pack_box_ensure(const char *box, const char *id)
{
	Profile p;
	char state[64];
	int fd, rc = 0;

	profile_load(&p, box);
	if (box_exists(box)) {
		box_state(box, state, sizeof(state));
		if (!strcmp(state, "running"))
			return 0;
	}
	fd = pack_create_lock();
	if (box_exists(box)) {
		if (pack_box_settled(box))
			rc = pack_box_outdated(box, &p);
		rc = rc < 0 ? 1 : rc > 0 ? pack_box_make(box, id, &p) : 0;
	} else {
		rc = pack_box_make(box, id, &p);
	}
	if (fd >= 0)
		close(fd);
	return rc;
}

/*
 * Start the box if it is not running, then wait for kdos-boxinit's marker.
 * The wait is the same contract the image lane keeps — `container_setup_done`
 * in podman's logs — so `box_wait_ready()` is shared rather than reimplemented.
 * Session restore starts every box the last session left running through
 * here, so a box with no profile — a distrobox — reaches it too: that one is
 * given a plain `podman start` and nothing else, never a remove or a compose.
 */
int pack_box_start(const char *box)
{
	KbArgv a = {0};
	char state[64];
	Profile p;
	int fd, rc = 1, old;

	/* The profile is what says which pack this box is made of, and both
	 * the recovery and the compose below need it. */
	profile_load(&p, box);

	box_state(box, state, sizeof(state));
	if (!strcmp(state, "running"))
		return 0;

	/* A BOX LEFT `stopping` IS NOT STARTABLE. A `podman stop` from outside
	 * this program that timed out on a box sharing the host's PID
	 * namespace (box.c), and podman then refuses a start with `container
	 * state improper`, which names nothing a reader can act on.
	 * `box_unstick` is the recovery, shared with the app-launch path in
	 * main.c. Only a pack box is removed, and the create path then runs
	 * again over the same packs; any other box that will not settle is
	 * left stuck with its writes, and this start fails. */
	switch (box_unstick(box, state, sizeof(state))) {
	case 3:
		if (pack_box_ensure(box, p.base + 5) != 0)
			return 1;
		break;
	case 4:
		pack_box_set_error("it is stuck stopping, and its writes are "
				   "inside its container");
		return 1;
	}
	/* A BOX WITH NO CONTAINER IS NOT MADE HERE. podman's refusal (`no
	 * container with name or ID`) names nothing a reader can act on, so
	 * the reason says what makes one. Only an exit of 1 from `podman
	 * container exists` is "none"; any other status leaves podman's own
	 * sentence to say what went wrong. */
	if (!strcmp(state, "absent")) {
		KbArgv q = {0};

		kb_argv_add(&q, "podman");
		kb_argv_add(&q, "container");
		kb_argv_add(&q, "exists");
		kb_argv_add(&q, box);
		kb_argv_end(&q);
		if (kb_run(&q) == 1) {
			pack_box_set_error("it has no container yet: its "
					   "application's first launch, or "
					   "`kdos-box create %s`, makes it",
					   box);
			kb_warn("%s: %s", box, g_box_err);
			return 1;
		}
	}
	/* Stopped, so a pack box whose container is out of date — over the
	 * session's runtime directory, under the scope of a login that has
	 * ended or is not this one, or with no scope where this login can give
	 * it one — is made again over its profile's packs before podman is
	 * asked to start it. A box with no profile is never removed or
	 * composed: it is started below with a plain `podman start`, as it is.
	 * The create lock is held from the state read to the start, so another
	 * login's start, which may remove and make the box again, sees it
	 * either stopped or started, never between. */
	fd = pack_create_lock();
	if (box_exists(box)) {
		box_state(box, state, sizeof(state));
		if (!strcmp(state, "running")) {
			rc = 0;
			goto out;
		}
		old = pack_box_settled(box) ? pack_box_outdated(box, &p) : 0;
		if (old < 0 ||
		    (old > 0 && pack_box_make(box, p.base + 5, &p) != 0))
			goto out;
	} else {
		/* Gone since the unlocked read: another login removed it and
		 * failed to make it again, so the reason is the one above. */
		pack_box_set_error("it has no container yet: its "
				   "application's first launch, or "
				   "`kdos-box create %s`, makes it", box);
		kb_warn("%s: %s", box, g_box_err);
		goto out;
	}

	/*
	 * THE RUNTIME DIRECTORY IS A VOLUME SOURCE, AND /run/user IS NEW EVERY
	 * BOOT. A box created in an earlier session finds its private directory
	 * gone, and podman refuses to start a container over a bind source
	 * that is not there.
	 */
	if (rundir_prepare(&p)
	    != 0) {
		pack_box_set_error("its private runtime directory could not be "
				   "made");
		kb_warn("%s: %s", box, g_box_err);
		goto out;
	}

	/*
	 * COMPOSE FIRST, BECAUSE THE OVERLAY DOES NOT SURVIVE A REBOOT.
	 * kdos-packd mounts a box's stack under `$XDG_RUNTIME_DIR`, which is
	 * tmpfs: after a restart the container is still there, still `created`,
	 * and the rootfs it was created over is gone. `podman start` then says
	 *
	 *   unable to start container "…": open mount point: no such file or
	 *   directory
	 *
	 * which is a box that worked until it was restarted — the worst kind of
	 * broken, and the one `kdos doctor` already asks about from the other
	 * end. Composing is idempotent: the daemon reference-counts its mounts,
	 * so a box that IS composed costs one round trip and nothing else.
	 */
	if (!strncmp(p.base, "pack:", 5)) {
		char merged[MAX_LINE];
		int crc = pack_compose(box, p.base + 5, merged, sizeof(merged));

		/* A ROOT THAT COULD NOT BE COMPOSED IS NOT STARTED. Over what
		 * the container was made with, podman would run a stale root
		 * left mounted by an earlier compose, or none at all. */
		if (crc < 0)
			pack_box_set_error("kdos-packd is not running — no pack "
					   "can be mounted");
		else if (crc > 0)
			pack_box_set_error("its packs could not be composed: %s",
					   merged[0] ? merged : "kdos-packd gave "
					   "no reason");
		if (crc != 0) {
			kb_warn("%s: %s", box, g_box_err);
			goto out;
		}
	}

	kb_argv_add(&a, "podman");
	kb_argv_add(&a, "start");
	kb_argv_add(&a, box);
	kb_argv_end(&a);
	rc = podman_run_reason(&a, box) != 0;
out:
	if (fd >= 0)
		close(fd);
	return rc;
}
