# Firewall

A [firewall]{.idx} decides which network traffic may reach your machine. The KDOS firewall is one
nftables ruleset. nftables is the Linux kernel's packet filter, and a ruleset is the list of rules
it follows. KDOS loads the ruleset at boot, before the network starts.

The policy has three parts:

- **Incoming traffic that nobody asked for is dropped**, apart from the few things a workstation
  has to receive: ICMP, mDNS, DHCPv6, NetBIOS name replies, WS-Discovery replies from the local
  network, `kdos share`'s croc announcement and connections from the local network, and a
  [hotspot]{.idx}'s DHCP and DNS requests.
- **Nothing is forwarded** (passed from one network to another through this machine) but the
  traffic of a hotspot, rootful containers and libvirt guests. A rootful container is one that
  root started.
- **Everything is let out.**

This page covers the files that make up the ruleset, opening a named service from the desktop or
the command line, adding rules of your own, checking what is loaded, and what to do when the
ruleset does not load.

## Installation

You do not have to install anything. [nftables](#port-nftables) provides [`nft`]{.idx}, the
command that reads and changes the kernel's rules, and is installed by `41_system`, a phase of the
build, on every image.
The ruleset and the script that loads it are part of the base filesystem: `fs/etc/nftables.conf`,
`fs/etc/nftables.d/` and `fs/etc/init.d/25_nftables.sh`.

The service is called `nftables`. Three things about it are useful to know:

- It is enabled on the live medium (the USB stick or disc image KDOS boots from) and on an
  installed system alike, and the installer offers no choice about it.
- It is not supervised, which means nothing watches it and restarts it. There is no program to
  keep running: `nft` hands the ruleset to the kernel and exits.
- It is the one service [`/etc/init.d/rcK`]{.idx}, the shutdown script, does not stop at shutdown.

Opening a named service, such as `https`, goes through [kdos-powerd](#port-kdos-powerd), a
background program (a daemon) that owns the list of names. It has two clients:

- `kdos-power firewall` on the command line.
- The **Firewall** page of System Settings, from [kcm-kdos-firewall](#port-kcm-kdos-firewall).
  This package also raises the notification that offers to let a blocked program in.

[iptables](#port-iptables), an older command for writing firewall rules, is installed too. It is
built over the nftables kernel interface. The firewall does not use it.

## Configuration

The ruleset is one main file and a directory of smaller files that the main file includes. A
script loads them at boot.

### /etc/nftables.conf

This file holds the policy. It comes from `fs/etc/nftables.conf`. It deletes and rebuilds its own
table, `inet filter`, and nothing else. A table is a named group of rules in the kernel, and other
programs keep tables of their own, which this file leaves alone. Its last step is to include every
drop-in, which is a file in `/etc/nftables.d/`:

<!-- kfs:include fs/etc/nftables.conf -->

What each rule is for is in [The firewall](../../kdos/02-user-guide/administration.md#the-firewall)
and [The firewall](../../kdos/03-architecture/security-model.md#the-firewall).

### /etc/nftables.d/

This directory is where extra rules go, yours included. Every `*.nft` file here is included at the
end of `nftables.conf`. A file here must add to `table inet filter`. It must not declare a table
or a chain hook of its own. A chain is a list of rules inside a table, and its hook line tells the
kernel when to run it; the main file has already declared both. The directory's `README`, from
`fs/etc/nftables.d/README`, gives the reasons:

<!-- kfs:include fs/etc/nftables.d/README -->

| File | Written by | Opens |
|:--|:--|:--|
| `40-podman.nft` | The base filesystem, `fs/etc/nftables.d/` | Forwarding and DNS for rootful podman's `podman*` bridges |
| `40-libvirt.nft` | The [libvirt](#port-libvirt) package | Forwarding, DHCP and DNS for libvirt's `virbr*` bridges |
| `50-kdos-services.nft` | The base filesystem, as the daemon writes it with every service closed; rewritten whole by [`kdos-powerd`]{.idx} | The named services that are on; each closed one counts the packets from another machine that knock on it |

The shipped `50-kdos-services.nft`:

<!-- kfs:include fs/etc/nftables.d/50-kdos-services.nft -->

### /etc/init.d/25_nftables.sh

This is the script that loads the ruleset at boot, and that `service start nftables` runs. Its
`start` branch checks the whole ruleset with `nft -c`, which tests a file without applying it, and
loads it only when the check passes:

<!-- kfs:include fs/etc/init.d/25_nftables.sh lines=76-105 pin=7c0b8360913f -->

A failed check at boot must not leave the machine with no filter, so the script has a fallback.
When the check fails and no `inet filter` table is loaded, `load_fallback` tries three things in
order:

1. It loads `/run/nftables-stopped.nft`, the table the last `stop` removed. That copy exists only
   between a stop and the next start that loads, which is what `service restart nftables` is.
2. It loads `nftables.conf` without its `include` line, so without the drop-ins. This is the boot
   case, since `/run` starts empty.
3. When that fails too, it loads a minimal drop policy written to `/run/nftables-fallback.nft`.

Either way the script reports `[FAIL]`, because the ruleset that is running is not the one that
was asked for.

The `stop` branch copies `inet filter` to `/run/nftables-stopped.nft`, readable by root alone,
then deletes the table and nothing else.

## Usage

Most commands in this section start with `sudo`, which runs a command as root, the administrator
account.

### Seeing what is loaded

Use these steps to confirm that the firewall is running and to read its rules.

1. Ask the service:

   ```bash
   sudo service status nftables
   ```

   It answers `nftables: ruleset loaded` or `nftables: no ruleset loaded`. Run it with `sudo`,
   because the kernel hands the ruleset only to root. As an ordinary user the command answers
   `nftables: needs root to read the ruleset`. `service list` shows that line in the nftables row
   whether a ruleset is loaded or not.

2. List the rules the kernel holds:

   ```bash
   sudo nft list table inet filter    # this firewall
   sudo nft list ruleset              # with the tables other programs add
   ```

   `nft list ruleset` on a fresh boot shows `table inet filter` and, with libvirt installed,
   libvirt's own `ip libvirt_network` and `ip6 libvirt_network`; podman and a NetworkManager
   hotspot add theirs while they run.

3. List the named services and whether each is open (any account):

   ```bash
   kdos-power firewall list
   ```

### Opening a named service

A named service is a short name, such as `https` or `ssh`, for the ports that a kind of server
listens on. Turning a name on lets other machines connect to those ports. The names, and the ports
each one opens, are compiled into `kdos-powerd`; the table is in
[firewall](../../kdos/04-programs/daemons.md#firewall).

Who may turn a service on or off depends on the route:

- **System Settings** asks polkit, the system service that decides whether a desktop program may
  do an administrative task. The person in the active session at the machine is asked for an
  administrator's password, which is then remembered for a few minutes. An SSH login or a session
  switched away from is refused.
- **`kdos-power` on the command line** works for root and for members of the `wheel` group, the
  accounts that `sudo` accepts, with no password. It is refused for every other account.

To open or close a service:

1. With the desktop: System Settings → **Firewall**. Turn the service's switch on or off and
   **Apply**, and type an administrator's password when asked.

2. From a shell, as a member of `wheel`:

   ```bash
   kdos-power firewall https on
   kdos-power firewall https off
   ```

   The first command opens the `https` service and the second closes it. A successful change
   prints `ok https on`. The daemon rewrites `50-kdos-services.nft`, checks the whole ruleset and
   reloads it. The change is in force at once and at every later boot. You can see the rule,
   `tcp dport 443 accept`, in the rewritten file and in the output of
   `sudo nft list chain inet filter input`.

3. Start the daemon that answers on the port, if it is not running. Opening a port in the firewall
   does not start the program behind it: opening `ipp`, for example, does not start CUPS. `ssh` is
   the exception: turning it on also starts `sshd` and enables it at boot; see
   [SSH server](ssh-server.md).

### Adding a rule of your own

Write your own rule when you need a port that no name covers.

1. Create a file of your own in [`/etc/nftables.d`]{.idx}, for example [`/etc/nftables.d/60-local.nft`]{.idx}.
   The file names the table and the `input` chain without a `type … hook` line, which re-opens
   the existing chain so that the rule is added to it:

   ```text
   table inet filter {
       chain input {
           tcp dport 3000 accept
       }
   }
   ```

   This example accepts TCP connections to port 3000. To open a port to one network only, match
   the source as well: `ip saddr 192.168.1.0/24 tcp dport 3000 accept`.

2. Check the whole ruleset without applying it:

   ```bash
   sudo nft -c -f /etc/nftables.conf
   ```

   No output means it would load. An error names the file and the line, as in
   `/etc/nftables.d/60-local.nft:3:29-29: Error: syntax error, unexpected newline`.

3. Apply it:

   ```bash
   sudo service start nftables
   ```

   `start` also reloads a firewall that is already running. The file deletes and rebuilds
   `inet filter` in one transaction, which the kernel applies whole or not at all, so a running
   container's address translation and a hotspot's tables survive.

4. Keep your rules out of `50-kdos-services.nft`. `kdos-powerd` rewrites that file whole at the
   next toggle, and a rule it does not recognise is dropped.

### Turning the firewall off

You can turn the firewall off for the current boot or at every boot.

1. For this boot only:

   ```bash
   sudo service stop nftables
   ```

   It prints `[KDOS] Removing nftables ruleset...` and deletes `inet filter` alone; libvirt's and
   podman's tables stay. The machine then accepts every connection until the next `start` or the
   next boot.

2. At every boot, with `sudo service disable nftables`. This writes a marker file,
   [`/etc/service.disabled/nftables`]{.idx}, and prints `Service 'nftables' disabled.`
   `sudo service enable nftables` removes the marker. The marker is described in
   [Choosing what starts at boot](services.md#choosing-what-starts-at-boot).

On the live medium the `disable` marker is lost at power-off unless a
[persistence store](live-persistence.md) exists.

## Tips

- `sudo nft monitor` prints every change to the ruleset as it happens. Use it to see whether a
  toggle reached the kernel.
- To log what the input chain drops while you debug, add `log prefix "nft-drop: " drop` to the
  `input` chain in a file that sorts after every other drop-in, such as `99-log.nft`. The drop-ins
  are read in name order, so a rule in a later file would never be reached. `sudo dmesg` shows each
  packet; it needs `sudo` because the kernel log is root's. Remove the file afterwards.
- Write rules in a drop-in instead of with `iptables`. `iptables` on KDOS is the nftables-backed
  `xtables-nft-multi`, and its rules go into tables of their own. `nftables.conf` neither loads
  nor removes those tables, and nothing restores them at boot. An `accept` there does not let in a
  packet this ruleset drops: a drop in any base chain on a hook is final. A base chain is one
  declared with a `type … hook` line, so the kernel runs it for every packet at that point.
- `kdos why /etc/nftables.conf` reports that no package owns the file: it comes from `fs/`.

## Troubleshooting

**The boot shows `[FAIL] nftables: /etc/nftables.conf does not load`.**
Read the script's boot log, which holds `nft`'s own error lines:

```bash
cat /run/kdos-init.nftables.log
```

The rest of the `[FAIL]` line says what was loaded instead:

- `loaded it without /etc/nftables.d` means a drop-in is wrong.
- `loaded the minimal drop policy` means the main file is wrong.

Fix the file the error names, check with `sudo nft -c -f /etc/nftables.conf`, and run
`sudo service start nftables`.

A line that reads `no ruleset could be loaded — input is NOT filtered` instead means even the
fallback failed. Check that the kernel has nftables with `sudo nft list tables`.

When you run the script by hand on a machine whose `inet filter` table is already loaded, the same
failure loads nothing and the line ends `keeping the current ruleset`.

**`nft -c` says `Chain "input" already exists in table inet 'filter' with different declaration`.**
The drop-in repeats the chain's `type filter hook …` line with another priority. Remove that line;
naming the table and the chain alone re-opens the existing one.

Leave the `type … hook` line and any `policy` out of a drop-in even when the check passes. A
`type … hook` line that matches the main file's exactly is accepted and adds to the same chain, so
the check does not catch it, and a `policy` on that line replaces the chain's own.

**`kdos-power firewall <name> on` prints `err the ruleset would not load; nothing changed`.**
A hand-written drop-in is broken, so the whole ruleset fails its check. The kernel keeps the rules
it had, and the daemon puts the previous `50-kdos-services.nft` back, so `firewall list` and the
next boot keep the previous state. Run `sudo nft -c -f /etc/nftables.conf`, fix the file it names,
and repeat the toggle.

`err the ruleset did not apply` is the same refusal from the kernel after the check passed, and
leaves the same previous state.

**`kdos-power firewall <name> on` prints `err cannot read the current rules`.**
`50-kdos-services.nft` exists but the daemon cannot read it. It could not put the file back if
the new ruleset were refused, so it changes nothing. Check the file with
`ls -l /etc/nftables.d/50-kdos-services.nft`; it belongs to root and is readable by its owner.
If it is damaged, delete it and repeat the toggle. The daemon writes the file whole, and with no
file every service starts from off, so turn the others back on afterwards.

**`kdos-power firewall` prints `err no service called that`.**
The name is not in the daemon's table. Run `kdos-power firewall list` for the names, or write a
drop-in.

**`kdos-power firewall` prints ``kdos-power: no kdos-powerd — `service start powerd` ``, or `err not permitted`.**
Start the daemon with `sudo service start powerd`, or run the command as a member of `wheel`.

**A hotspot's clients join and get no address.**
The input rules for `10.42.0.0/16` are missing or a drop-in drops that traffic first. Check
`sudo nft list chain inet filter input` for the `ip saddr 10.42.0.0/16` lines.

**A rootful container reaches nothing, or a libvirt guest gets no address.**
Check that `40-podman.nft`, or `40-libvirt.nft`, is in `/etc/nftables.d`, and that
`sudo nft list chain inet filter forward` shows its rules.

**A rule added by hand vanished.**
It was in `50-kdos-services.nft`, which `kdos-powerd` rewrites whole. Move it to a file of your own.

## Known gaps

- [Security](../../kdos/06-reference/known-gaps.md#security): the summary of what the system,
  the firewall included, does not protect, with the live medium's known passwords
- [What is not protected](../../kdos/03-architecture/security-model.md#what-is-not-protected): the
  full statement

## See also

- [The firewall](../../kdos/02-user-guide/administration.md#the-firewall),
  [Opening a service](../../kdos/02-user-guide/administration.md#opening-a-service) and
  [Adding your own rules](../../kdos/02-user-guide/administration.md#adding-your-own-rules): the
  user guide
- [The firewall](../../kdos/03-architecture/security-model.md#the-firewall): the policy and why
  the load is checked
- [firewall](../../kdos/04-programs/daemons.md#firewall): the `kdos-powerd` verb and its table
- [/etc/nftables.conf](../../kdos/06-reference/configuration.md#etcnftablesconf): the reference
- [SSH server](ssh-server.md), [Services](services.md), [NetworkManager](networkmanager.md),
  [Boxes](boxes.md), [Virtual machines](virtual-machines.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 412.* Previous: [411. Fingerprints, FIDO keys and smart cards](fingerprint-fido-smartcards.md) · [Contents](../README.md) · Next: [413. SSH server](ssh-server.md)
