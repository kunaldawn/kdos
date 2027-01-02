# Backups

Nothing is backed up until you set it up. KDOS uses [restic]{.idx}, which keeps encrypted
[snapshots]{.idx term="snapshot (restic)"} of your folders in a **repository**, a directory on another disk or on
remote storage. There are two ways to run it, and both can share one repository:

- **Kup**, the **Backups** page of System Settings: plans set up with the mouse.
- **`kdos backup run`**: one snapshot, described in a file, which a [timer]{.idx term="timer line"} can run every
  night.

## Installation

[restic](#port-restic), [kup](#port-kup) and `kdos backup run` are on the base image, and so is
[rsync](#port-rsync). These are added with `sudo kdos update install <port>`:

- [rclone](#port-rclone), for restic repositories on remote storage
- [partclone](#port-partclone), for images of whole filesystems
- [deja-dup](#port-deja-dup), GNOME's backup program over restic

## Configuration

Kup is configured on its own page. `kdos backup run` uses three files in your home.

**`~/.config/kdos/backup.conf`** names the repository and the folders. As shipped:

<!-- kfs:include fs/etc/skel/.config/kdos/backup.conf -->

Write each path in full, because `~` and `$HOME` are not expanded. A path cannot contain `#`. A ninth `include` or
`exclude` line is ignored without a message.

**`~/.config/kdos/backup.pass`** holds the repository's password and nothing else, with mode 0600. You make it
yourself. `password-file` in `backup.conf` can name another file.

**`~/.config/kdos/timers.d/10-backup.timer`** holds the nightly job, at 03:40, commented out.

## Usage

On the live medium your home is in memory, so keep the repository on another disk. These files too are lost at
power-off without a [persistence store](live-persistence.md).

### Setting up a plan in Kup

1. Open System Settings → **Backups**, turn backups on and choose **Add New Plan**.
2. Choose **Restic** as the type. Then choose the folders, the destination, the schedule and the password.
3. Press **Apply**. The tray applet shows the plan's state.

A plan whose destination is an external drive runs when you plug the drive in.

### Setting up kdos backup run

1. Create the repository, on another disk than the one it protects if you can. restic asks for a new password
   twice:

   ```bash
   sudo install -d -o "$USER" /srv/backup
   restic -r /srv/backup/restic init
   ```

2. Put the password in the password file with an editor, and make the file private:

   ```bash
   nano ~/.config/kdos/backup.pass
   chmod 600 ~/.config/kdos/backup.pass
   ```

3. Edit `~/.config/kdos/backup.conf`. Set `repo`, and give one `include` line for each folder.
4. Run one backup:

   ```bash
   kdos backup run
   ```

On a machine with two slots, do not keep a repository under `/var`. It belongs to one slot, and a
later update erases it. `/srv` and `/home` are shared by both.

### Backing up to a USB disk

1. Give the disk a [label](filesystems-and-fstab.md#labelling-a-filesystem), `backup` for example. It is then always
   mounted at `/run/media/<user>/backup`.
2. Mount it from Dolphin, and create the repository:

   ```bash
   restic -r /run/media/$USER/backup/restic init
   ```

3. Set `repo` to that path.

`kdos backup run` does not mount the disk, and exits 10 when it is not there.

### Backing up every night

1. Uncomment the line in `~/.config/kdos/timers.d/10-backup.timer`.
2. Run `service --user restart timers`.

The job runs only while you are logged in, unless you run `loginctl enable-linger`. A failure is only logged, in
`$XDG_RUNTIME_DIR/ksvc/kdos-svc.timers.log` and the system log, so check now and then that new snapshots appear.

### Restoring a file or folder

In Dolphin, open `restic:/` followed by the repository's path, or click **Show Files** on a Kup plan in the tray.
Each snapshot is a folder. Copy what you want out of it.

From a terminal, this restores one folder from the newest snapshot into `~/Restored`:

```bash
restic -r /srv/backup/restic --password-file ~/.config/kdos/backup.pass \
    restore latest --target ~/Restored --include /home/kdos/Documents
```

The files land under their full path, `~/Restored/home/kdos/Documents`.

### Checking and pruning the repository

`kdos backup run` never deletes a snapshot, so its repository only grows. Kup prunes its own snapshots and leaves
these alone.

```bash
R="-r /srv/backup/restic --password-file $HOME/.config/kdos/backup.pass"
restic $R snapshots                                          # what is there
restic $R check                                              # is the repository sound
restic $R forget --tag kdos --keep-daily 7 --keep-weekly 5 --keep-monthly 12 --prune
```

**`forget --prune` deletes every snapshot outside the policy.** Without `--tag kdos` it deletes Kup's too.

### Backing up the system's own files

Kup and `kdos backup run` read only what you can read. To save all of `/etc`, make a repository with
`sudo restic -r /srv/backup-etc init`, and put its password in `/root/.config/restic.pass`, mode 0600. Then add a file
such as [`/etc/kdos/timers.d/40-etc-backup.timer`]{.idx}:

```text
etc-backup  -H 2 -M 50 -s 8h  --  restic -r /srv/backup-etc --password-file /root/.config/restic.pass --no-cache backup /etc
```

Start it with `sudo service restart timers`. It runs with nobody logged in. The format is on
[Timers](timers.md#the-line).

### Imaging a whole filesystem

`partclone` copies the used blocks of an unmounted filesystem. The second command erases the partition it restores
to:

```bash
sudo partclone.ext4 -c -s /dev/sdb1 -o /srv/backup/sdb1.img     # back up
sudo partclone.ext4 -r -s /srv/backup/sdb1.img -o /dev/sdb1     # restore
```

Each filesystem has its own program, such as `partclone.btrfs`. To image the root, boot the live medium.

## Tips

- Restore one folder as a test before you need it.
- Keep a copy of the password elsewhere. Without it nobody can read the repository.
- With an encrypted root, [save the LUKS header](encrypted-root.md#keeping-a-copy-of-the-header) too.

## Troubleshooting

`kdos backup run` exits 0 when the snapshot was made:

| Exit | Cause and remedy |
|---|---|
| 1 | The message names it: no `backup.conf` (copy it from `/etc/skel/.config/kdos/`), no `repo` or `include` line, or a password file that is missing or not mode 0600 |
| 3 | The snapshot was made, but some files could not be read |
| 10 | No repository at `repo`: the disk is not mounted, the path is wrong, or you did not run `restic init` |
| 11 | Another restic holds the lock. If none is running, run `restic -r <repo> --password-file ~/.config/kdos/backup.pass unlock` |
| 12 | The password file does not hold this repository's password |
| 127 | restic is not installed |

**A Kup plan says it failed.** Choose **Show Log File** in the plan's menu.

**The nightly backup never runs.** Check that the line is uncommented, that you have logged in since the boot, and
that `service --user status timers` runs. A line with a wrong time is skipped without a message; `snooze -n -H 3 -M
40 true` prints when it would run.

## Known gaps

- [The native applications have been opened, not used](../../kdos/06-reference/known-gaps.md#the-native-applications-have-been-opened-not-used)
- [Features whose library has no port](../../kdos/06-reference/known-gaps.md#features-whose-library-has-no-port)

## See also

- [Backups](../../kdos/02-user-guide/administration.md#backups) in the user guide
- [`~/.config/kdos/backup.conf`](../../kdos/06-reference/configuration.md#configkdosbackupconf): every key
- [Timers](timers.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 411.* Previous: [410. Disk health](disk-health.md) · [Contents](../README.md) · Next: [412. sudo, PAM and polkit](sudo-pam-polkit.md)
