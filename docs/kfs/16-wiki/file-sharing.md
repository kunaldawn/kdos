# File sharing

This page is for anyone who wants to reach files on other machines, or share files with them. It
covers five jobs:

- opening a Windows ([SMB]{.idx term="Samba"}) share as an ordinary user. SMB is the protocol
  Windows uses to share folders over a network;
- mounting and exporting [NFS]{.idx}, the Unix network file system. To mount a share is to attach
  it to a directory so that its files appear there, and to export a folder is to offer it to other
  machines;
- running a Samba server, which shares your own folders over SMB;
- keeping folders in step between machines with Syncthing;
- sending a single file with `kdos share`.

Two related subjects are on other pages. Finding the machines on the network by name is on
[Avahi and mDNS](avahi-and-mdns.md). Each server on this page also needs a name, such as `smb`,
turned on in the [firewall]{.idx}, the part of the system that decides which network connections
are let in. Those names are explained in the KDOS book's
[Opening a service](../../kdos/02-user-guide/administration.md#opening-a-service).

## Installation

A [port](../../kdos/06-reference/glossary.md#port) is the recipe a KDOS package is built from.
Every port on this page is on the installation image except syncthing, gvfs and
kdenetwork-filesharing (Dolphin's **Share** tab). `sudo kdos update install <port>` adds one of
those three (see [Installing software](updating.md#installing-software)).

The table lists each task, the ports that do it, and what starts the program.

| Task | Ports | What starts it |
|:--|:--|:--|
| Opening an SMB share as a user | [kio-extras](#port-kio-extras), its `smb:/` worker, in Dolphin and every KDE program | the program, on use |
| Mounting an SMB share as root | [cifs-utils](#port-cifs-utils) | `mount -t cifs`, by hand |
| Mounting with a Kerberos ticket | [krb5](#port-krb5), [cifs-utils](#port-cifs-utils) | the kernel, through `request-key`, on the mount |
| Serving SMB | [samba](#port-samba), with [kdenetwork-filesharing](#port-kdenetwork-filesharing) for Dolphin's **Share** tab | `83_samba`, at boot once `sambashare` has a member or something is shared; the first login of an account just added to `sambashare` starts it through [kded-kdos](#port-kded-kdos) and [kdos-powerd](#port-kdos-powerd) |
| Mounting and serving NFSv4 | [nfs-utils](#port-nfs-utils) | `72_nfsd`, once [`/etc/exports`]{.idx} names a share; `63_gssd`, once [`/etc/krb5.keytab`]{.idx} exists |
| Syncing folders | [syncthing](#port-syncthing) | **File Sync** in the application menu, by hand |
| Sending one file | [croc](#port-croc), [kdos-tools](#port-kdos-tools) (`kdos share`) | by hand |
| Shares in GTK file managers | [gvfs](#port-gvfs) | the session bus, on first use |

The table names three server scripts: `72_nfsd`, `63_gssd` and `83_samba`. Each is a service
script, a file in `/etc/init.d` that starts a background program when the machine boots. Three
things hold for all three scripts:

- Each is installed by its port and exists only while the port is installed.
- None of them is among the installer's service choices.
- Each one skips itself at boot, with a `[SKIP]` line, while it has nothing to serve.

The next table says what each script waits for, and the line it prints while it is skipped.

| Script | Starts once | Its line while skipped |
|---|---|---|
| `83_samba` | some account can share (see below) | `[SKIP] samba: no account shares folders`, in `/run/kdos-init.samba.log` |
| `72_nfsd` | `/etc/exports` names a share | `[SKIP] nfsd: no share in /etc/exports`, in `/run/kdos-init.nfsd.log` |
| `63_gssd` | `/etc/krb5.keytab` exists | `[SKIP] gssd: no /etc/krb5.keytab`, in `/run/kdos-init.gssd.log` |

`service status nfsd` names the daemon it watches, `nfsv4.exportd`. A daemon is a program that
runs in the background.

The servers behave the same on the live medium and on an installed system. The live medium is the
installation image, started without installing it. What differs is where the configuration lives:

- On the live medium `/etc` is in memory and is lost at power-off, unless a persistence store
  exists ([`kdos persist`](../../kdos/04-programs/kdos-command.md#kdos-persist)).
- On an installed system it is on the root filesystem.

## Configuration

The sections below show the configuration files these ports ship, and the scripts that decide
when each server starts. The steps for each task are under [Usage](#usage).

### /etc/request-key.d/cifs.spnego.conf

Kerberos is a network sign-in system that proves who you are with a ticket in place of a password.
A Kerberos mount needs the kernel to ask [`cifs.upcall`]{.idx} for a ticket. The krb5 port
installs the rule that joins them:

<!-- kfs:include ports/core/auth/krb5/build.sh lines=58-60 pin=866a2c35ec7c -->

### /etc/samba/smb.conf

`smb.conf` is the Samba server's configuration file. The image ships a standalone server whose
shares are the users' own usershares, made from Dolphin's **Share** tab. A usershare is a share
that an ordinary user defines, without editing `smb.conf`. The file comes from
`fs/etc/samba/smb.conf`:

<!-- kfs:include fs/etc/samba/smb.conf -->

#### When the server starts

The samba port's service script starts [`smbd`]{.idx} alone: no `nmbd` and no `winbindd`. `smbd`
is the Samba program that serves files.

With a non-empty `smb.conf`, the script makes the usershare directory at every boot. The directory
is owned by root, with group `sambashare` and mode 1770, which a package cannot carry. That mode
lets only root and the members of `sambashare` write a share there. The script then starts `smbd`
only if one of these holds:

- the `sambashare` group has a member in `/etc/group`;
- a share is already waiting in that directory: a regular file, not a symbolic link (which `smbd`
  would refuse), whose name does not begin with `:` (`net usershare` writes each share through a
  `:tmp` file it renames);
- `smb.conf` has a section other than `[global]`.

Otherwise it prints `[SKIP] samba: no account shares folders`, and nothing listens on the SMB
ports:

<!-- kfs:include ports/core/servers/samba/build.sh lines=64-107 pin=175ae4664f83 -->

`smbd` has to be running before the first share can be made. `net usershare add` turns every
name in a share's access list, Dolphin's `Everyone` among them, into a Windows security id (SID).
It does that by asking the local `smbd`. With `smbd` down it fails with "cannot convert name … to
a SID" and writes no share.

#### Starting the server at a member's first login

An account the Share tab has just added to `sambashare` is a member from its next login, which can
come before the next boot. Three steps make sure the server is running for it:

1. [kded-kdos](#port-kded-kdos), loading in a session that can write into the usershare directory,
   calls `StartFileSharing` once on [kdos-powerd](#port-kdos-powerd)'s `io.kdos.Power1` interface.
2. The daemon asks polkit for `io.kdos.filesharing.start`. Polkit is the service that decides
   whether a program may carry out an administrative action, and this action is granted with no
   prompt to the person at the machine.
3. The daemon then runs `/etc/init.d/83_samba.sh start`, which makes the same test again and
   starts nothing when `smbd` already runs. The daemon refuses while
   `/etc/service.disabled/samba` exists.

Leaving the group or removing the last share leaves `smbd` running, serving nothing, until the next
boot, which then does not start it.

#### Where Samba keeps its files

The configure options set where Samba keeps its files:

- the configuration under [`/etc/samba`]{.idx};
- the lock files under `/var/lib/samba/lock`;
- the password database under `/var/lib/samba/private`;
- the logs under [`/var/log/samba`]{.idx}.

<!-- kfs:include ports/core/servers/samba/build.sh lines=16-25 pin=0e692c40a402 -->

The lock directory is not Samba's default `/var/lock/samba`, because that is in `/run/lock`, which
every account can write to. There, any Samba client run before `smbd`, `net usershare` among them,
would make the directory as its own user. `smbd` would then refuse the `msg.lock` directory
inside, which is not root's, and exit at every start. `/var/lib/samba/lock` belongs to the
package, owned by root with mode 0755, so a client makes nothing in it and still works.

`smbd` creates neither `/var/log/samba` nor `/var/cache/samba`. Both exist on the live medium and
on an installed system, for two reasons:

- The package claims them, and the image carries every directory a package claims under `/var/log`
  and `/var/cache`, empty ([110_iso](../15-image/110-iso.md)).
- The service script also creates both before each start, so emptying `/var/log` does not cost the
  server its log.

If they are missing, `testparm` reports `ERROR: cache directory /var/cache/samba
does not exist`. The server's log lines then go only to `/run/kdos-svc.samba.log`, the log of the
supervisor ([ksvc](../../kdos/06-reference/glossary.md#ksvc), the program that watches a daemon
and starts it again if it stops), among them
*Unable to open new log file '/var/log/samba/log.smbd'*.

### /etc/exports and the NFS scripts

`/etc/exports` is the file that lists the folders the NFS server offers, and to whom. nfs-utils
installs two service scripts.

`72_nfsd` is the NFSv4 server. It skips itself until `/etc/exports` has a line that is not blank
or a comment. It then starts the kernel server with NFSv3 turned off (`-N 3 -V 4`):

<!-- kfs:include ports/core/filesystem/nfs-utils/build.sh lines=42-85 pin=cf2fd59498b6 -->

`63_gssd` is the Kerberos half of an NFS client, for a `sec=krb5` mount. It skips itself until
`/etc/krb5.keytab`, the file that holds this machine's Kerberos keys, exists and is not empty:

<!-- kfs:include ports/core/filesystem/nfs-utils/build.sh lines=87-118 pin=636d88dec6c6 -->

### Syncthing's first configuration

[`kdos-syncthing`]{.idx} is the command behind **File Sync**. It gives a user who has no Syncthing
configuration the one below. This configuration keeps discovery on the local network and turns
off the global announce server, relays, NAT traversal and usage reporting:

<!-- kfs:include ports/core/transfer/syncthing/build.sh lines=25-39 pin=d26f6670d135 -->

The wrapper looks for an existing configuration first, and writes the file above only where there
is none:

<!-- kfs:include ports/core/transfer/syncthing/build.sh lines=42-64 pin=955202c41d00 -->

### croc

`croc` is the program that carries a file from one machine to another. `kdos share` hands the
transfer to `croc`, and `/usr/bin/croc` is a wrapper that keeps every transfer on the local
network. `croc-relay` is the same program with upstream's default relay:

<!-- kfs:include ports/core/transfer/croc/build.sh lines=25-30 pin=316ed867bd46 -->

## Usage

Each section below is one task, from start to finish. Commands that begin with `sudo` run as root,
the administrator account.

### Opening an SMB share from the desktop

1. In Dolphin, open **Network** in the Places panel, then **Shared Folders (SMB)**. It lists the
   file servers that answer mDNS, NetBIOS or WS-Discovery, three ways a machine announces itself
   on a network. You can also type the address in the location bar: `smb://fileserver/projects`.
2. Give your account on the server and its password when asked. **Remember password** keeps it
   in KWallet, KDE's password store.
3. The share opens as a folder. **Add to Places** keeps it in the Places panel. Every KDE program
   opens and saves files there directly; a program that is not KDE's is given a local copy.

GTK applications reach the same shares through gvfs, as `smb://server/share`.

### Mounting an SMB share from a terminal

Some programs need a real path in the filesystem. For those, `mount.cifs` mounts a share into the
filesystem. It has to run as root. The first command makes an empty directory for the share, and
the second mounts the share there, with its files shown as owned by your account:

```bash
sudo mkdir -p /mnt/share
sudo mount -t cifs //fileserver/projects /mnt/share -o username=you,uid=$(id -u),gid=$(id -g)
```

With a Kerberos ticket, `kinit you@EXAMPLE.ORG` first and mount with `-o sec=krb5,cruid=$(id -u)`.

Mount on a directory of its own rather than on `/mnt`. On the live medium `/mnt` holds the boot
medium at `/mnt/iso` and the persistence store at `/mnt/persist`, and a mount over `/mnt` hides
both until it is undone.

### Mounting an NFS export

1. Mount it as root, naming version 4, on a directory of its own:

   ```bash
   sudo mkdir -p /mnt/share
   sudo mount -t nfs4 fileserver:/srv/share /mnt/share
   ```

   `mount.nfs4` returns once the mount is made, and `sudo umount /mnt/share` undoes it. `/etc/mtab` is a
   link to the kernel's own list, `/proc/self/mounts`, so the helper keeps no table of its own.

2. An NFSv3 server needs `-o nolock` on the client, which keeps file locks on this machine. This
   has not been tested against an NFSv3 server, because this machine's own server speaks NFSv4
   only:

   ```bash
   sudo mount -t nfs -o vers=3,nolock fileserver:/srv/share /mnt/share
   ```

3. To let an ordinary account mount the export, list it in `/etc/fstab`, the file that lists
   filesystems and the directories they are mounted on. Give the line the `user` option, and
   `noauto` so the boot does not try it:

   ```
   fileserver:/srv/share  /mnt/share  nfs4  user,noauto  0 0
   ```

   The account then runs `mount /mnt/share` without `sudo`. Of the `fstab` lines an ordinary
   account might mount, only an NFS one works this way. util-linux's `mount` is not setuid, which
   means it does not run with root's rights when an ordinary account starts it. But it hands the
   line to `mount.nfs`, which is setuid root and checks the `user` option itself (see
   [setuid binaries](../../kdos/03-architecture/security-model.md#setuid-binaries) and
   [Adding a disk to fstab](filesystems-and-fstab.md#adding-a-disk-to-fstab)).

   Unmounting still takes `sudo umount /mnt/share`. An ordinary account may unmount only a mount
   recorded as its own, and nothing records it, because `/etc/mtab` is the kernel's list and keeps
   no owner. Neither the mount nor the unmount has been tested on a booted image.

### Serving a folder over SMB

Dolphin's **Share** tab comes from kdenetwork-filesharing, which is not on the image. Install it
first with `sudo kdos update install kdenetwork-filesharing`.

1. In Dolphin, right-click the folder → **Properties** → **Share**.
2. Tick **Share with SMB**. The first time, the tab says you are not in `sambashare`. **Make Me a
   Group Member** asks for an administrator's password. Log out and in again. The tab says to
   restart the system, but a new login is enough, and that login starts `smbd` with no prompt.
3. Back on the tab, **Set Samba password** asks for an administrator's password a second time and
   creates your entry in Samba's password database. Samba keeps this password apart from the
   login password. It is the one other machines sign in with.
4. Home folders are mode 0700, so the tab says the folder needs extra permissions. **Fix
   Permissions** lets others pass through your home folder (`o+x`), not list it, so `smbd` can
   reach the shared folder.
5. Choose who may read or write it, and **OK**. The share is a usershare under
   `/var/lib/samba/usershares`, and the running `smbd` picks it up at once. With `smbd` down the
   tab reports that `Everyone` cannot be converted to a SID, and no share is made.
6. Open the firewall to other machines:

   ```bash
   kdos-power firewall smb on
   ```

   or turn on **smb** on System Settings → **Firewall**. `smb` opens TCP 445 only.

A terminal does the same work with these commands:

- A member of `sambashare` makes the same share with
  `net usershare add <name> <path> "<comment>" <acl> guest_ok=n` while `smbd` runs.
- A share defined in `smb.conf` below `[global]` is served too.
- `sudo service start samba` starts `smbd` when nothing else has.
- `testparm -s` checks the file.
- `smbclient -L localhost -U <you>` lists what is served.

On the live medium, the shares, the group membership and the Samba password under
`/var/lib/samba/private` are all held in memory and are gone at the next reboot, unless the medium
has a persistence store ([Live persistence](live-persistence.md)).

### Serving a folder over NFS

1. Add the export to `/etc/exports`, in the form `exports(5)` describes, for example
   `/srv/share 192.168.1.0/24(rw,sync,no_subtree_check)`.
2. Start the server:

   ```bash
   sudo service start nfsd
   ```

   If it is already running, `sudo exportfs -r` applies the edited file instead.

3. Open the firewall:

   ```bash
   kdos-power firewall nfs on
   ```

   `nfs` opens TCP 2049. The server speaks NFSv4 only, so no portmapper port is needed.
   `cat /proc/fs/nfsd/versions` prints `-3 +4 +4.1 +4.2` while it runs.

The live medium needs a different arrangement. Its root filesystem is an
[overlay](../../kdos/06-reference/glossary.md#overlay), which the kernel's NFS server cannot
export, and an NFSv4 client reaches every export through the root. A mount of any export below `/`
fails with *mount.nfs4: mounting <server>:/srv/share failed, reason given by server: No such file or
directory*, whatever filesystem the export is on.

Instead, export a filesystem of its own, such as a mounted disk, as the server's root with
`fsid=0`, and mount it as `<server>:/`. The commands below mount a disk at `/srv/nfs`, write that
one export into `/etc/exports`, and start the server:

```bash
sudo mkdir -p /srv/nfs
sudo mount /dev/sdb1 /srv/nfs
echo '/srv/nfs 192.168.1.0/24(rw,sync,no_subtree_check,fsid=0)' | sudo tee /etc/exports
sudo service start nfsd
```

and on the client, `sudo mount -t nfs4 <server>:/ /mnt/share`. Mounted from this machine itself,
such an export is writable by the account that owns its top directory.

An export below `/` on an installed system, whose root is a real filesystem, has not been tested.

### Syncing a folder with Syncthing

1. On each machine, open **File Sync** from the application menu. It runs `kdos-syncthing` in a terminal
   and serves the web interface on `127.0.0.1:8384`. Closing the terminal stops syncing.
2. On each machine, open the firewall name:

   ```bash
   kdos-power firewall syncthing on
   ```

   It opens TCP 22000 and UDP 22000 for syncing and UDP 21027 for discovery.

3. In the web interface, add the other machine's device ID and share a folder with it.

### Sending one file

1. Send it:

   ```bash
   kdos share report.pdf
   ```

   The window shows the command that receives it, with its code word, and the code as a QR code
   when the window is large enough to hold it whole. A notification names the same command.

2. On the other machine, receive it:

   ```bash
   CROC_SECRET=<code> croc --local
   ```

   croc on Linux and macOS refuses a code given on its command line and reads it from
   `CROC_SECRET`; `croc --local` alone asks for it. On Windows the command is
   `croc --local <code>`, which the window also shows. A machine that is not KDOS needs the
   `--local`, because the sender is found only on the local network.

   It has to be another machine on the same local network: croc's local discovery ignores its own
   machine. The shipped firewall lets croc's announcement (UDP 9999) and its connections (TCP 9009
   to 9013) in from private and link-local addresses, so two KDOS machines need no firewall name
   turned on.

**Send with a Code Word** in a file's context menu in Dolphin runs the same command in a terminal
of its own. Every option is in [kdos share](../../kdos/04-programs/kdos-command.md#kdos-share).

## Tips

- A `.local` name and a bare NetBIOS name in an `smb://` address are resolved by the network
  view's own discovery. A name you put in `/etc/hosts` is tried first and wins.
- Dolphin's **Share** tab and `net usershare` need membership of `sambashare` (gid 65); see
  [Users and groups](users-and-groups.md).
- `kdos why /etc/init.d/83_samba.sh` names the package that owns a file and the recipe it was built
  from.

## Troubleshooting

**Dolphin's network view lists nothing, or not the machine you want.** The list is whatever
answered an mDNS query, a NetBIOS broadcast and a WS-Discovery probe at that moment. A machine that
is asleep, on another subnet or behind a router that does not forward multicast is missing. Type
its name or address instead. Check that Avahi runs (`service status avahi`).

**A Kerberos mount fails with `Required key not available`.** The kernel found no ticket. Check
`klist` as the user who asked for the mount, and run `kinit` again when the ticket has expired.
[`/etc/request-key.d/cifs.spnego.conf`]{.idx} and `cifs.upcall` must both be there.

**`smbd` does not start.** Read what its script printed at boot:

```bash
cat /run/kdos-init.samba.log
```

- `[SKIP] samba: no account shares folders` is the normal line on a machine where nobody is in
  `sambashare` and nothing is shared: `smbd` starts at the next login of the first member.
- `[SKIP] samba: no /etc/samba/smb.conf` means the file was removed or emptied.

The file holds the boot's output only; a later `sudo service start samba` prints on the terminal.

If a member's login did not start `smbd`, look in that session's log.
`grep io.kdos.kded ~/.local/share/sddm/wayland-session.log` shows whether the module asked (it
does not in a session that is not yet in `sambashare`) and what `kdos-powerd` answered. A refusal
also raises a *Folder sharing unavailable* notification. Otherwise run `testparm -s`, and read the
supervisor's log, `/run/kdos-svc.samba.log`, and `/var/log/samba/log.smbd`.

**The Share tab says sharing is not set up, or a share is refused.** Check two things:

- The usershare directory must be root's, group `sambashare`, mode 1770:
  `ls -ld /var/lib/samba/usershares`. `sudo service restart samba` makes it again.
- Your account must be in `sambashare` in this session: `id`.

**Another machine cannot reach this one's share.** The firewall drops it. `kdos-power firewall
list` shows which names are on; `smb` serves SMB and `nfs` serves NFS.

**`mount -t nfs4` never returns.** The mount is already made: `grep nfs /proc/mounts` lists it and
its files can be used. `/etc/mtab` is missing, and `mount.nfs4` loops trying to update it. There
are two ways out:

- Kill it (`sudo pkill -x mount.nfs4`) and restore the link,
  `sudo ln -s ../proc/self/mounts /etc/mtab`.
- Mount with `-n`, which tells the helper not to record the mount.

**An NFSv3 mount is refused when it asks for locking.** There is no `rpcbind` for `rpc.statd` to
register with. Mount with `-o nolock`.

**The receive ends with `found no relay addresses`.** It heard no sender. The sender must be
another machine, on the same network, with `kdos share` still waiting in its window; a firewall
on a machine that is not KDOS has to let in UDP 9999 and TCP 9009 to 9013 from the local network.

**Two Syncthing machines do not find each other.** Both need the `syncthing` firewall name on, and
both must be on the same network: global discovery and relays are off in the configuration
`kdos-syncthing` writes.

## Known gaps

- [An NFSv3 mount needs `-o nolock`](../../kdos/06-reference/known-gaps.md#an-nfsv3-mount-needs--o-nolock)
- [Kerberos is built and has never been given a ticket](../../kdos/06-reference/known-gaps.md#kerberos-is-built-and-has-never-been-given-a-ticket):
  a Kerberos share mount and `63_gssd` have not been used against a real domain
- An NFS export below `/` cannot be mounted from a live session; see
  [Serving a folder over NFS](#serving-a-folder-over-nfs)
- Not run on a booted image: Dolphin's Share tab, a `kdos share` transfer, and Syncthing between
  two machines

## See also

- [Firewall](../../kdos/04-programs/kdos-settings.md#firewall): opening the `smb` service, and the
  prompt that offers to let a sharing program in
- [Syncing and serving on the network](../../kdos/02-user-guide/administration.md#syncing-and-serving-on-the-network): Syncthing, mosh and Caddy
- [Services](../../kdos/02-user-guide/administration.md#services): `72_nfsd`, `63_gssd` and `83_samba` in the boot order
- [Opening a service](../../kdos/02-user-guide/administration.md#opening-a-service): every firewall name
- [Avahi and mDNS](avahi-and-mdns.md), [Firewall](firewall.md),
  [Storage and removable media](storage-and-removable-media.md),
  [Live persistence](live-persistence.md), [Services](services.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 421.* Previous: [420. Wireless regulatory domain](wireless-regulatory-domain.md) · [Contents](../README.md) · Next: [422. Avahi and mDNS](avahi-and-mdns.md)
