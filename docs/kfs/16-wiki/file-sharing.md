# File sharing

This page opens and serves Windows ([SMB]{.idx term="Samba"}) and [NFS]{.idx} shares, keeps folders in step
with Syncthing, and sends a single file to another machine.

## Installation

| Task | Port |
|---|---|
| Opening SMB shares in Dolphin | [kio-extras](#port-kio-extras) |
| Mounting SMB shares as root | [cifs-utils](#port-cifs-utils), with [krb5](#port-krb5) for Kerberos |
| Mounting SMB shares from a window | [smb4k](#port-smb4k), to install |
| Serving SMB | [samba](#port-samba), and [kdenetwork-filesharing](#port-kdenetwork-filesharing) for Dolphin's **Share** tab, to install |
| Mounting and serving NFS | [nfs-utils](#port-nfs-utils) |
| Shares in GTK file managers | [gvfs](#port-gvfs), to install |
| Keeping folders in step | [syncthing](#port-syncthing), to install |
| Sending one file | [croc](#port-croc), through `kdos share` |

Install those marked so by name:

```bash
sudo kdos update install kdenetwork-filesharing syncthing
```

The servers start at boot only when they have something to do:

| Service | Starts once |
|---|---|
| `samba` | The group `sambashare` has a member, a folder is shared, or `smb.conf` defines a share |
| `nfsd` | [`/etc/exports`]{.idx} names a share |
| `gssd`, for Kerberos NFS mounts | [`/etc/krb5.keytab`]{.idx} exists |

## Configuration

### /etc/samba/smb.conf

KDOS ships a server with no shares of its own. Members of `sambashare` add theirs, and a share you define
below `[global]` is served as well. Printers are not shared. The settings are:

<!-- kfs:include fs/etc/samba/smb.conf lines=41-55 pin=bc3fca26474a -->

Check the file after an edit with `testparm -s`. The users' shares are in `/var/lib/samba/usershares`, and
the logs in [`/var/log/samba`]{.idx}.

### /etc/exports

Each line names a folder and who may mount it, as `exports(5)` describes. The server speaks NFSv4 only.

### Syncthing

[`kdos-syncthing`]{.idx} gives a new user a configuration that finds machines on the local network only:
global discovery, relays, NAT traversal and usage reports are off.

## Usage

### Opening an SMB share from the desktop

In Dolphin, open **Network**, then **Shared Folders (SMB)**, or type an address such as
`smb://fileserver/projects`. **Remember password** keeps the password in KWallet, and **Add to Places** keeps
the folder in the side panel.

KDE programs work on the files directly, and other programs get a copy. For a real path, install `smb4k`,
which mounts shares under `/run/smb4k/<user>/`, or mount the share yourself.

### Mounting an SMB share

```bash
sudo mkdir -p /mnt/share
sudo mount -t cifs //fileserver/projects /mnt/share -o username=you,uid=$(id -u),gid=$(id -g)
```

With Kerberos, run `kinit you@EXAMPLE.ORG` first and use `-o sec=krb5,cruid=$(id -u)`.

Do not mount on `/mnt` itself: on the live medium that hides the boot medium and the persistence store.

### Mounting an NFS export

```bash
sudo mkdir -p /mnt/share
sudo mount -t nfs4 fileserver:/srv/share /mnt/share
sudo umount /mnt/share
```

An NFSv3 server needs `nolock`, which keeps file locks on this machine:

```bash
sudo mount -t nfs -o vers=3,nolock fileserver:/srv/share /mnt/share
```

To let an ordinary account run `mount /mnt/share`, add this line to `/etc/fstab`. Unmounting still takes
`sudo`.

```text
fileserver:/srv/share  /mnt/share  nfs4  user,noauto  0 0
```

### Serving a folder over SMB

1. Install `kdenetwork-filesharing`. In Dolphin, right-click the folder → **Properties** → **Share**.
2. Tick **Share with SMB**, and press **Make Me a Group Member**. Log out and in again; a restart is not
   needed.
3. Press **Set Samba password**. Like step 2, it asks for an administrator's password. Other
   machines sign in with the Samba password, not your login password.
4. If the tab says the folder needs more permissions, press **Fix Permissions**. It lets the server pass
   through your home folder, not list it.
5. Choose who may read and write, and press **OK**.
6. Open the firewall:

   ```bash
   kdos-power firewall smb on
   ```

In a terminal, a member of `sambashare` does the same while the server runs:

```bash
sudo service start samba
net usershare add <name> <path> "<comment>" <acl> guest_ok=n
smbclient -L localhost -U <you>
```

`<acl>` is who may use the share: `Everyone:R` to read, `Everyone:F` to write as well.

On the live medium, shares and Samba passwords are lost at power-off unless there is a
[persistence store](live-persistence.md).

### Serving a folder over NFS

Add a line to `/etc/exports`:

```text
/srv/share 192.168.1.0/24(rw,sync,no_subtree_check)
```

Start the server and open the firewall. If the server runs already, `sudo exportfs -r` reads the file again.

```bash
sudo service start nfsd
kdos-power firewall nfs on
```

**On the live medium**, only a filesystem of its own can be exported, such as a mounted disk, and only as
the root of the server, with `fsid=0`. Put your partition in place of `/dev/sdb1`. This writes `/etc/exports`
anew, and drops any line already in it:

```bash
sudo mkdir -p /srv/nfs
sudo mount /dev/sdb1 /srv/nfs
echo '/srv/nfs 192.168.1.0/24(rw,sync,no_subtree_check,fsid=0)' | sudo tee /etc/exports
sudo service start nfsd
kdos-power firewall nfs on
```

The client then mounts `<server>:/`.

### Syncing a folder with Syncthing

1. On both machines, open the firewall:

   ```bash
   kdos-power firewall syncthing on
   ```

2. On both, open **File Sync** from the menu. Its page is `127.0.0.1:8384`. Closing the terminal stops
   syncing.
3. On the page, add the other machine's device ID and share a folder with it.

### Sending one file

```bash
kdos share report.pdf
```

The window shows the command to type on the other machine, with a code word. On Linux and macOS:

```bash
CROC_SECRET=<code> croc --local
```

On Windows it is `croc --local <code>`. The receiver must be a different machine on the same local network.
In Dolphin, use **Send with a Code Word** in the file's menu.
[kdos share](../../kdos/04-programs/kdos-command.md#kdos-share) has the options.

## Tips

- A `.local` name works in an `smb://` address. Names in `/etc/hosts` are tried first.
- `smbd` keeps running after you remove the last share, until the next boot.

## Troubleshooting

**Dolphin's network view does not list a machine.** It lists only what answered just now. Type the machine's
name or address instead. If nothing is listed, check `service status avahi`.

**A Kerberos mount fails with `Required key not available`.** Run `klist` as the user who asked for the
mount, and `kinit` again if the ticket has expired.

**`smbd` does not start.** See why, then check the settings:

```bash
cat /run/kdos-init.samba.log
testparm -s
sudo tail /var/log/samba/log.smbd
```

`[SKIP] samba: no account shares folders` is normal until somebody shares. Joining `sambashare` takes effect
at your next login, which starts the server. A *Folder sharing unavailable* notification gives the reason when
it cannot. For a service turned off, run `sudo service enable samba`, then
`sudo service start samba`.

**The Share tab says sharing is not set up, or refuses a share.** `id` must list `sambashare`. Then
`sudo service restart samba` makes the shares' directory again. *Cannot be converted to a SID* means `smbd`
is not running.

**Another machine cannot reach the share.** Run `kdos-power firewall list` and open `smb` or `nfs`.

**`mount -t nfs4` never returns.** The mount is made, but `/etc/mtab` is missing. End the command and restore
the link:

```bash
sudo pkill -x mount.nfs4
sudo ln -s ../proc/self/mounts /etc/mtab
```

**`croc` ends with `found no relay addresses`.** It heard no sender. `kdos share` must still be waiting, on
another machine in the same network. A firewall on a machine that is not KDOS must let in UDP 9999 and TCP
9009 to 9013.

**Two Syncthing machines do not find each other.** Both need `syncthing` open in the firewall, and both must be
on the same network.

## Known gaps

- [An NFSv3 mount needs `-o nolock`](../../kdos/06-reference/known-gaps.md#an-nfsv3-mount-needs--o-nolock)
- [Kerberos is built and has never been given a ticket](../../kdos/06-reference/known-gaps.md#kerberos-is-built-and-has-never-been-given-a-ticket)
- Dolphin's Share tab, a `kdos share` transfer, Syncthing between two machines, an NFS export below `/`
  on an installed system, and an NFS mount by an ordinary account have not been tried on a booted image

## See also

- [Sharing a folder](../../kdos/02-user-guide/administration.md#sharing-a-folder): the short version
- [Starting Samba for a shared folder](../../kdos/04-programs/daemons.md#starting-samba-for-a-shared-folder)
- [Avahi and mDNS](avahi-and-mdns.md), [Firewall](firewall.md),
  [Filesystems and fstab](filesystems-and-fstab.md), [Users and groups](users-and-groups.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 425.* Previous: [424. Wireless regulatory domain](wireless-regulatory-domain.md) · [Contents](../README.md) · Next: [426. Avahi and mDNS](avahi-and-mdns.md)
