# sudo, PAM and polkit

An administrator on KDOS is an account in the [`wheel`]{.idx} group. [`sudo`]{.idx} lets it run a
command as root after its own [password]{.idx}. [polkit]{.idx} answers the system's daemons when the
desktop asks for something privileged. Both check passwords through [PAM]{.idx}, as every login does.

Use this page to make somebody an administrator, to add a rule of your own, or to find out why
something was refused.

## Installation

Everything is on the image: [sudo](#port-sudo), [pam](#port-pam), [polkit](#port-polkit) with
[`pkexec`]{.idx}, [`pkaction`]{.idx} and [`pkcheck`]{.idx}, and
[polkit-kde-agent-1](#port-polkit-kde-agent-1), which shows the password dialog. The service `polkitd`
runs the daemon.

## Configuration

### sudo

[`/etc/sudoers`]{.idx} is upstream's file, and reads every file in [`/etc/sudoers.d`]{.idx}. KDOS's
rule is `/etc/sudoers.d/00-sudo`:

<!-- kfs:include ports/core/auth/sudo/build.sh lines=58-63 pin=2c5a24852ff3 -->

The last line lets `wheel` run any command as anyone. `secure_path` is the `PATH` those commands get,
and `env_keep` lets [`sudoedit`]{.idx} open the editor you chose.

### PAM

Each program that checks a password has a file in [`/etc/pam.d/`]{.idx term="/etc/pam.d"}, and most
include the shared [`system-auth`]{.idx term="/etc/pam.d/system-auth"}. A program with no file of its
own is refused.
[The login stacks](../../kdos/03-architecture/security-model.md#the-login-stacks) lists them all.

This is [`/etc/pam.d/sudo`]{.idx}. A finger is tried first, if the account has one enrolled, and then
the password:

<!-- kfs:include ports/core/auth/sudo/build.sh lines=35-57 pin=3d042633c00e -->

`su` and `passwd` do not use PAM. They read `/etc/shadow` themselves.

### polkit

Each thing a program may ask for is an action with an id, and the action's own policy gives the
answer. The person at the machine may suspend, join a network or mount a stick with no password. For
more, the dialog asks for the password of any member of `wheel`.

KDOS's changes are in `/etc/polkit-1/rules.d/50-kdos.rules`. At the machine, and never over SSH, a
member of `wheel` edits network connections and **mounts, unlocks and formats internal disks with no
password**. The whole list is in
[What `50-kdos.rules` changes](../../kdos/03-architecture/security-model.md#what-50-kdosrules-changes).

Packages put their rules in `/usr/share/polkit-1/rules.d`. polkit reads both directories as one list,
in the order of the file names, and the first rule that answers wins.

## Usage

### Running a command as root

```bash
sudo <command>
sudoedit /etc/chrony/chrony.conf     # edit a root-owned file in your own editor
sudo -l                              # what you may run
sudo -k                              # ask for the password again next time
```

`pkexec <command>` does the same through the desktop's dialog.

### Making an account an administrator

```bash
sudo usermod -aG wheel alice         # from her next login
sudo gpasswd -d alice wheel          # take it back
```

`wheel` also controls [KDOS's own daemons](../../kdos/04-programs/daemons.md#who-may-ask-for-what).
Treat it as root.

### Adding a sudo rule of your own

A rule can let an account run one command without joining `wheel`. Put it in a new file, because an
update of `sudo` writes `00-sudo` again.

1. Open the file with [`visudo`]{.idx}. It checks the file when you save, and asks `What now?` if there is
   a mistake: type `e` to go back and correct it. `sudo` skips a line it cannot read:

   ```bash
   sudo visudo -f /etc/sudoers.d/50-local
   ```

2. Write the rule, with the full path of the command:

   ```text
   alice ALL=(root) /usr/sbin/service restart chrony
   ```

3. Check every file, then run `sudo -l` as `alice`:

   ```bash
   sudo visudo -c
   ```

### Unlocking sudo with a fingerprint

Enrol a finger in System Settings → **Users** → **Configure Fingerprint Authentication**, or with
`fprintd-enroll`. `sudo` then waits for the finger before it asks for the password. See
[Fingerprints, FIDO keys and smart cards](fingerprint-fido-smartcards.md), which covers a security
key too.

### Checking what polkit grants

```bash
pkaction                     # every action id
pkaction --action-id org.freedesktop.NetworkManager.network-control --verbose
pkcheck --action-id org.freedesktop.NetworkManager.network-control --process $$; echo $?
```

The second command prints the policy: `implicit active` is the answer at the machine, `implicit
inactive` in a session switched away from, and `implicit any` everywhere else, such as SSH.

The third asks about this shell. `0` is allowed, `1` refused, and `2` means that a password is needed.
Add `--allow-user-interaction` to get the dialog.

### Adding a polkit rule of your own

1. Find the action's id in `pkaction`. polkit does not log what it was asked.

2. Write the rule in a file that sorts after `50-kdos.rules`:

   ```bash
   sudo tee /etc/polkit-1/rules.d/60-local.rules > /dev/null << 'EOF'
   polkit.addRule(function (action, subject) {
       if (action.id == "org.example.action" && subject.isInGroup("wheel"))
           return polkit.Result.YES;
   });
   EOF
   ```

3. Test it with `pkcheck`. polkit reads a changed file within seconds, and needs no restart.

**Only root may be able to write the file.** polkit runs every rule it finds, whoever owns it. A grant
to `wheel` gives nothing new, and a grant to any other group does.

## Tips

- Every `sudo` command is in [`/var/log/auth.log`]{.idx}, and so is every refusal.
- Over SSH nothing can show polkit's dialog, so an action that needs a password is refused. Use `sudo`
  there.
- To see who is refused an action, log it from a rule of your own, such as `60-log.rules`. It returns
  nothing, so it changes no answer. The line goes to `/var/log/auth.log`:

  ```javascript
  polkit.addRule(function (action, subject) {
      if (action.id.indexOf("org.freedesktop.NetworkManager.") == 0 && !subject.isInGroup("wheel"))
          polkit.log("not granted: " + action.id + " for " + subject.user);
  });
  ```

## Troubleshooting

**`alice is not in the sudoers file.`** She is not in `wheel`, or joined it after this session started.

**`sudo` prints a syntax error.** A file in `/etc/sudoers.d` has a mistake, and `sudo` skips that line.
`sudo visudo -c` names it. If `sudo` now refuses everyone, use a root shell. With `root` locked there is
none, so
[repair it from the live medium](recovering-an-unbootable-system.md#repairing-from-the-live-medium).

**`sudo` over SSH pauses before it asks for the password.** It waits for a finger on the machine's own
reader. `sudo fprintd-delete <user>` removes the prints.

**The Wi-Fi switch, or joining a network, does nothing.** polkit may be down:

```bash
service status polkitd
cat /run/kdos-init.polkitd.log
```

If the log says `no polkitd account`, make it, then start the service:

```bash
sudo groupadd -r polkitd
sudo useradd -r -g polkitd -d /nonexistent -s /sbin/nologin polkitd
sudo service start polkitd
```

**A program says it is not authorised, and the account is in `wheel`.** Run `pkcheck` for the action.
On `2`, no dialog could be shown. Check that the agent runs, and that your session is the active one:

```bash
pgrep -a polkit-kde-auth
loginctl show-session $XDG_SESSION_ID -p Active
```

**A rule of yours does nothing.** `sudo grep polkitd /var/log/auth.log` shows its errors, such as
`Error compiling script`.

## Known gaps

- [Membership of `wheel` is effectively root](../../kdos/06-reference/known-gaps.md#security)
- [A fingerprint unlocks `sudo` and the lock screen, and nothing else](../../kdos/06-reference/known-gaps.md#a-fingerprint-unlocks-sudo-and-the-lock-screen-and-nothing-else)

## See also

- [polkit and the authentication agent](../../kdos/03-architecture/security-model.md#polkit-and-the-authentication-agent): who asks, and what is granted
- [setuid binaries](../../kdos/03-architecture/security-model.md#setuid-binaries): `sudo`, `unix_chkpwd` and the rest
- [Users and groups](users-and-groups.md), [Logs](logs.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 412.* Previous: [411. Backups](backups.md) · [Contents](../README.md) · Next: [413. Login and autologin](login-and-autologin.md)
