# Firewall

The KDOS [firewall]{.idx} drops what arrives from the network unless this machine asked for it or a rule
lets it in. Everything going out is allowed. This page shows how to open a service, add a rule of your own,
and repair a ruleset that does not load.

## Installation

The firewall is on every image and is loaded at boot, before the network starts.

| Part | From |
|---|---|
| [`nft`]{.idx}, which loads and shows rules | [nftables](#port-nftables) |
| The services you open by name | [`kdos-powerd`]{.idx}, with [kdos-powerd](#port-kdos-powerd)'s command `kdos-power firewall` |
| The **Firewall** page, and the question when a program is blocked | [kcm-kdos-firewall](#port-kcm-kdos-firewall) |

The service is `nftables`. No program keeps running: `/etc/init.d/25_nftables.sh` gives the rules to the
kernel and ends.

## Configuration

### /etc/nftables.conf

This file holds the policy. It lets in replies, ping, discovery on the local network, `kdos share`, and a
[hotspot]{.idx}'s requests for addresses and names. It forwards only for a hotspot, containers run as root
and libvirt's guests. Its last line includes your own files:

<!-- kfs:include fs/etc/nftables.conf -->

### /etc/nftables.d/

| File | Holds |
|---|---|
| `50-kdos-services.nft` | The services opened by name. `kdos-powerd` writes the whole file at each change, so never edit it |
| `40-podman.nft` | Access for containers run as root |
| `40-libvirt.nft` | Access for libvirt's guests, from the [libvirt](#port-libvirt) package |
| Your own, such as `60-local.nft` | Rules you add |

Files are read in name order, and only those ending in `.nft`.

## Usage

### Seeing what is loaded

```bash
kdos-power firewall list             # the named services, and which are open
sudo service status nftables         # whether a ruleset is loaded
sudo nft list table inet filter      # this firewall's rules
sudo nft list ruleset                # with those of libvirt, podman and a hotspot
```

### Opening a named service

On the desktop, use System Settings → **Firewall**, which asks for an administrator's password and
refuses a session that is not the one on the screen. In a terminal, root and the members of `wheel` need no
password:

```bash
kdos-power firewall https on
kdos-power firewall https off
```

The change holds at once and at every later boot. The
[table of names](../../kdos/04-programs/daemons.md#firewall) gives the ports of each.

Opening a port does not start the program behind it. Only `ssh` does both; see [SSH server](ssh-server.md).

### Adding a rule of your own

For a port with no name, write a file such as [`/etc/nftables.d/60-local.nft`]{.idx}:

```text
table inet filter {
    chain input {
        tcp dport 3000 accept
    }
}
```

Use this table and chain, with no `type … hook` line and no `policy`: a `policy` here would replace the
firewall's own. To open the port to one network only, write
`ip saddr 192.168.1.0/24 tcp dport 3000 accept`.

Check the file, then load it:

```bash
sudo nft -c -f /etc/nftables.conf
sudo service start nftables
```

No output from the first command means the rules are good. `start` also reloads a running firewall, and
leaves the rules of containers and hotspots alone.

### Turning the firewall off

**The machine then accepts every connection.**

```bash
sudo service stop nftables           # until the next start or boot
sudo service disable nftables        # at every boot; `enable` turns it on again
```

On the live medium, `disable` is forgotten at power-off unless there is a
[persistence store](live-persistence.md).

## Tips

- `sudo nft monitor` prints each change to the rules as it happens.
- To see what is dropped, put `log prefix "nft-drop: " drop` in the `input` chain of a file that sorts last,
  such as `99-log.nft`, load it, and read `sudo dmesg`. Remove it afterwards.
- Do not use `iptables`. Its rules go into other tables, cannot let in what this firewall drops, and are
  gone at the next boot.

## Troubleshooting

**The boot shows `[FAIL] nftables: /etc/nftables.conf does not load`.** The log names the file and the line:

```bash
cat /run/kdos-init.nftables.log
```

The end of the `[FAIL]` line says what protects the machine meanwhile:

| It says | What is loaded |
|---|---|
| `loaded it without /etc/nftables.d` | The policy alone. One of the files in `/etc/nftables.d` is wrong, and no opened service is reachable |
| `loaded the minimal drop policy` | Replies and ping only. `/etc/nftables.conf` is wrong |
| `put back the ruleset the stop removed`, `keeping the current ruleset` | The rules from before |
| `input is NOT filtered` | Nothing. Check the kernel with `sudo nft list tables` |

Correct the file, then check and load it as [above](#adding-a-rule-of-your-own).

**`nft -c` says `Chain "input" already exists … with different declaration`.** Remove the `type … hook` line
from your file.

**`kdos-power firewall` prints an error:**

| Message | What to do |
|---|---|
| `err the ruleset would not load; nothing changed`, `err the ruleset did not apply` | One of your files is wrong. Find it with `sudo nft -c -f /etc/nftables.conf` |
| `err cannot read the current rules` | `50-kdos-services.nft` is damaged. Delete it and repeat the command. Every service starts closed, so open the others again |
| `err no service called that` | Use a name from `kdos-power firewall list`, or write a rule |
| `err not permitted` | Use a `wheel` account, or `sudo` |
| `no kdos-powerd` | `sudo service start powerd` |

**A hotspot's clients, a container or a libvirt guest reach nothing.** See that the rules are loaded:

```bash
sudo nft list chain inet filter input      # a hotspot: the 10.42.0.0/16 lines
sudo nft list chain inet filter forward    # containers and guests
```

**A rule you added is gone.** It was in `50-kdos-services.nft`. Put it in a file of your own.

## Known gaps

- [Security](../../kdos/06-reference/known-gaps.md#security): what the system does not protect

## See also

- [Opening a service](../../kdos/02-user-guide/administration.md#opening-a-service): the short version
- [The firewall](../../kdos/03-architecture/security-model.md#the-firewall): why the policy is as it is
- [SSH server](ssh-server.md), [Access point](access-point.md), [Services](services.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 416.* Previous: [415. Fingerprints, FIDO keys and smart cards](fingerprint-fido-smartcards.md) · [Contents](../README.md) · Next: [417. SSH server](ssh-server.md)
