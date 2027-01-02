# Administration

This chapter is for the person who looks after a KDOS machine. Most tasks have a page in System
Settings, and each is given here as a command or a file too. You need a terminal and `sudo`.

When something is wrong, start with [Diagnosing](#diagnosing). When the desktop is gone, press
`Ctrl+Alt+F2` for a text login.

**Change the password first.** On the live medium the account is `kdos` with the password `kdos`. If a
machine still has it, run `passwd`.

## Services

A service is a script in `/etc/init.d`, such as `70_sshd.sh`. KDOS has no systemd; you use `service`:

```sh
service list                    # every service, whether it starts at boot, and its state
service status sshd
sudo service start sshd
sudo service stop sshd
sudo service restart sshd
sudo service enable sshd        # start it at every boot, from the next one
sudo service disable sshd       # do not start it at boot
```

Give `enable` and `disable` the full name that `service list` prints. They record what you type: `ssh`
in place of `sshd` does nothing.

A service that exits is started again after five seconds. `service status` shows its last exit code, and
`(crash loop: …)` when it keeps failing. Its own words are in `/run/kdos-svc.<name>.log`, and what its
script said at boot is in `/run/kdos-init.<name>.log`. Both files are gone after a restart.

`service disable` makes an empty file, `/etc/service.disabled/<name>`, and `enable` deletes it.

### Your own services

Some services belong to you: the session bus, sound, `ssh-agent`, your timers and your boxes. They start
at your first login and stop after your last.

```sh
service --user list
service --user restart pipewire        # when sound has stopped
loginctl enable-linger                 # keep them running with no login
```

Their logs are in `$XDG_RUNTIME_DIR/ksvc/kdos-svc.<name>.log`.

### What starts at boot

Every service starts by itself, except the SSH server and the ones you unticked in the installer. A
number in the script's name gives the order.

| Services | What they do |
|---|---|
| `udev`, `modules`, `lvm`, `hostname`, `sysctl`, `cgroups`, `mqueue`, `run-media`, `utmps`, `live-root` | Devices, drivers, LVM volumes, the host name and kernel settings |
| `zram`, `oomd` | Compressed swap, and ending the heaviest program before memory runs out |
| `dmesg`, `syslog` | The [logs](#logs) |
| `nftables` | The [firewall](#the-firewall), before the network |
| `networkmanager`, `modemmanager`, `network` | The network. `network` is a plain DHCP client, used when NetworkManager is missing or disabled |
| `encrypted-dns`, `avahi`, `mdns` | [Encrypted DNS](#encrypted-dns), and `.local` names |
| `chrony` | The clock |
| `dbus`, `elogind`, `polkitd`, `accounts`, `turnstiled`, `settingsd` | Logins, permissions, and the settings pages |
| `timers`, `crond` | [Periodic jobs](#periodic-jobs) |
| `sysupdated`, `packd`, `powerd`, `energyd` | System updates, packs, the firewall's names and the accent, energy use |
| `tlp`, `tlppd`, `thermald` | Battery and heat. `thermald` is a port to install |
| `alsa`, `bluetooth`, `pcscd`, `boltd`, `iio-sensor-proxy`, `switcheroo-control`, `spacenavd`, `lircd` | Sound levels, Bluetooth, smart cards, Thunderbolt, rotation, a second GPU, 3D mice, infrared remotes |
| `smartd`, `mdmonitor`, `xfs_healer`, `lsmd` | Disk health, written to the system log |
| `cups`, `cups-browsed`, `ipp-usb` | [Printing](#printing) |
| `spice-vdagentd`, `vboxservice`, `vmtoolsd` | Guest tools, each in its own kind of virtual machine |
| `plasma-setup`, `live-installer`, `live-screenreader` | The first-start wizard, and the live medium's extras |

### Servers you set up

These start once their package is installed and their setup is done. Install one with
`sudo kdos update install <package>`. To reach it from another machine, open its
[firewall name](#opening-a-service) as well.

| Service | What it is | It starts once |
|---|---|---|
| `sshd` | SSH login, on every machine | `sudo kdos-power firewall ssh on`, which also opens the port |
| `samba` | Windows file sharing | Someone may share; see [Sharing a folder](#sharing-a-folder) |
| `nfsd` | NFSv4 file sharing (`nfs-utils`) | `/etc/exports` names a share. After an edit, run `sudo exportfs -r` |
| `gssd` | Kerberos for NFS mounts (`nfs-utils`) | `/etc/krb5.keytab` exists |
| `libvirtd`, `virtlogd` | Virtual machines (`libvirt`) | Installed. Members of `libvirt` manage them |
| `hostapd` | [An access point](#an-access-point-with-hostapd) | `/etc/hostapd/hostapd.conf` exists |
| `postgresql` | A database, on this machine only | `sudo -u postgres initdb -D /var/lib/postgres/data` |
| `radicale` | Calendars and contacts | `/etc/radicale/users` has a line `name:hash`, with the hash from `openssl passwd -6` |
| `maddy` | A mail server | `sudo -u maddy maddy creds create <address>` and `sudo -u maddy maddy imap-acct create <address>` |
| `prosody` | XMPP chat | `sudo prosodyctl adduser <user>@<host>`, and `sudo prosodyctl cert generate <host>` for a certificate |
| `mumble-server` | Voice chat (`mumble`) | `sudo -u mumble-server mumble-server -supw <password>` |
| `ngircd` | IRC | `/etc/ngircd.conf` has content. Start from `/etc/ngircd.conf.example` |
| `mosquitto` | MQTT | `/etc/mosquitto/mosquitto.conf` has content. Start from the `mosquitto.conf.example` beside it. It listens on this machine only until you add `listener 1883` |
| `minidlna` | Films and music for televisions | `/etc/minidlna.conf` has content. Start from `/etc/minidlna.conf.example` |
| `gnuhealth` | GNU Health | `/etc/gnuhealth/trytond.conf` names a database `uri` |
| `kiwix-serve` | Offline Wikipedia on port 8080 (`kiwix-tools`) | `/var/lib/kiwix/library.xml` lists an archive |
| `kolibri` | Offline courses on port 8081 | It holds a channel |
| `llama-server` | A language model on port 8082 (`llama.cpp`) | A `.gguf` model is under `/usr/share/llama.cpp/models` |
| `tor` | A SOCKS proxy on `127.0.0.1:9050` | `sudo cp /etc/tor/torrc.sample /etc/tor/torrc` |
| `nut` | A UPS | `MODE` in `/etc/nut/nut.conf` is `standalone`, `netserver` or `netclient` |
| `snmpd` | SNMP (`net-snmp`) | `/etc/snmp/snmpd.conf` has content |
| `babeld` | Mesh routing | `/etc/babeld.conf` has content |
| `step-ca` | A certificate authority | `sudo STEPPATH=/etc/step-ca step-cli ca init`, and the password in `/etc/step-ca/password.txt`, mode 600 |
| `brltty` | Braille and speech on the consoles | `/etc/brltty.conf` exists; see [Accessibility](accessibility.md#turning-brltty-on) |

After the setup, run `sudo service start <name>` or restart the machine.

### Services that skip themselves

A service that has nothing to do on this machine says so at boot with a `[SKIP]` line, and stays down.
That is normal: no Thunderbolt port, no RAID array, no second GPU, no infrared receiver, no set-up
server. `service list` shows it enabled and down.

`thermald`, `smartd`, `mdmonitor` and `xfs_healer` can also find this out after they start. The log then
says `a final status: not restarting`.

### Services with no daemon

Some scripts apply a setting and finish, so there is no process to show. `service status sysctl` says
`sysctl: applied`, and `service status nftables` says whether the rules are loaded. `lvm`, `nftables`
and `tlp` show their state only with `sudo`.

### Shutdown

`poweroff`, `reboot` and Plasma's buttons stop every service in reverse order. The firewall stays loaded
until the power is off.

## Periodic jobs

To run a command at set times, use a crontab (`crontab -e`, or System Settings → Task Scheduler) or a
timer file. A timer can catch up after the machine slept; cron cannot.

### Your own jobs

Put a line in a file ending `.timer` in `~/.config/kdos/timers.d/`:

```text
# NAME  WHEN  --  COMMAND
photos  -H 20 -M 15 -s 4h  --  rsync -a /home/alice/Photos/ /run/media/alice/disk/Photos/
```

```sh
service --user restart timers     # read the files again
snooze -n -H 20 -M 15             # the next five times it would run
```

- `-H 20 -M 15` is 20:15. `-d /2` is every second day. `man snooze` lists the rest.
- `-s 4h` lets a job that the machine slept through run up to four hours late, once.
- A time that passed while the machine was **off** is missed. Adding `-t FILE` counts from that file's
  date instead, so a job that touches the file each time catches up.
- A line with a mistake, or whose command is not installed, is skipped. Check its times with `snooze -n`.
- The command is not a shell line: no pipes, no redirection and no quotes. Put those in a script.

Your jobs run from your first login to your last. Two are ready in your home: `20-updatedb.timer` keeps
the [file index](#finding-a-file-by-name), and `10-backup.timer` is the nightly [backup](#backups),
commented out. KDOS also checks your [boxes' autostop](applications.md#idle-boxes) every ten minutes.

### The machine's jobs

Jobs that must run with nobody logged in go in `/etc/kdos/timers.d/`, in the same format, and run as
root. `service status timers` shows them. Apply a change with `sudo service restart timers`. Two ship:

| File | When | What |
|---|---|---|
| `10-update-check.timer` | 04:17 | Compares what is installed with what is offered. It downloads nothing |
| `20-fstrim.timer` | 12:47 | `fstrim -a`, which keeps an SSD fast |

## The login screen

Set the theme, the session and automatic login in System Settings → **Login Screen (SDDM)**. Its file is
`/etc/sddm.conf.d/kde_settings.conf`, which wins over KDOS's `00-kdos.conf` beside it. To stop an
automatic login by hand, delete the `[Autologin]` lines there.

If the login screen fails three times in a minute, a text login appears on the first console instead.
`tty2` (`Ctrl+Alt+F2`) is always a text login.

After an automatic login, the password wallet asks for its own password the first time a program needs a
secret. Your shell profile runs before the desktop starts, so a command in it that waits also holds up
the desktop.

The logs are `/var/log/sddm.log` and, for the session, `~/.local/share/sddm/wayland-session.log`.

## Users and groups

System Settings → **Users** adds, changes and removes accounts. At a prompt:

```sh
sudo useradd -m -G users,audio,video,render,input -s /bin/bash alice
sudo passwd alice
```

Add `wheel` to the list for an administrator. Always keep `audio` in it: `-G` replaces the default list,
and without that group sound breaks up under load. Make the folders the terminal mail and calendar
programs expect, as the new user:

```sh
mkdir -p ~/Mail ~/.local/share/calendars/personal ~/.local/share/addressbooks/personal
```

To remove an account with its home directory, end its programs first:

```sh
sudo loginctl terminate-user alice
sudo pkill -u alice
sudo userdel -r alice
```

`userdel` refuses an account that still has a program running. If the account logs in automatically,
change that first.

**Administrators** are the members of `wheel`. They use `sudo` with their own password, and answer the
desktop's password prompts. At the machine itself, they also edit network connections and mount, unlock
or **format internal disks with no password**.

**Any other account** can use the desktop, join networks, use USB sticks and power the machine off. For
root's work it needs root's password:

```sh
su -c 'usermod -aG wheel alice'      # make alice an administrator, from her next login
```

These groups open hardware:

| Group | For |
|---|---|
| `dialout` | Serial adapters, debug probes, radios, instruments, cameras, scanners and phones |
| `audio`, `video`, `render` | Sound, the graphics card and webcams, GPU computing |
| `input` | Game controllers' raw access |
| `lpadmin` | Managing printers |
| `cdrom` | Optical drives |
| `kvm` | Sharing display buffers with a virtual machine. Running one needs no group |
| `tty` | Writing to other people's terminals |

Box apps need a range of IDs for each account. If `grep alice /etc/subuid` prints nothing, add a range of
65536 to `/etc/subuid` and `/etc/subgid` that overlaps no other line.

[The security model](../03-architecture/security-model.md#polkit-and-the-authentication-agent) has the
exact rules.

### Another login shell

```sh
sudo kdos update install fish        # or zsh
chsh -s /usr/bin/fish
```

It applies at your next login. `chsh -s /bin/bash` goes back.

### A security key for sudo

A FIDO2 key can answer `sudo` with a touch. Install the module and register the key, touching it when it
blinks:

```sh
sudo kdos update install pam_u2f
mkdir -p ~/.config/Yubico
pamu2fcfg > ~/.config/Yubico/u2f_keys
```

**Open a root shell with `sudo -i` in a second terminal and leave it open.** A mistake in the next step can
lock everyone out of `sudo`. Then run `sudoedit /etc/pam.d/sudo` and add this line above
`auth include system-auth`:

```text
auth      sufficient  pam_u2f.so cue
```

Without the key, `sudo` asks for the password as before. To need both, put
`auth required pam_u2f.so cue` below the `system-auth` line instead. Test with `sudo -k; sudo true`
before you close the root shell. Check the line again after an update. The lock screen
[takes no key](../06-reference/known-gaps.md#a-security-key-unlocks-nothing-until-you-add-it-to-a-pam-stack).

## Storage

**USB sticks and disks** are mounted from Dolphin or the Device Notifier, under
`/run/media/<user>/<label>`. At a prompt:

```sh
udisksctl status
udisksctl mount -b /dev/sdb1
udisksctl unlock -b /dev/sdb1          # an encrypted stick
udisksctl power-off -b /dev/sdb        # safe to pull out
```

A Windows disk that was not shut down cleanly opens
[read-only](../06-reference/known-gaps.md#a-disk-windows-left-in-use-opens-read-only).

**The check at boot.** Every filesystem in `/etc/fstab` with a non-zero last field is checked and repaired
where that is safe. One that still has errors is mounted anyway, and the splash says so. Read
`/run/kdos-fsck.log`, then repair it from `tty2`.

**LVM.** A volume group plugged in after the start needs `sudo vgchange -aay`.

**Swap.** Any swap in `/etc/fstab` is used. Before it comes zram, compressed swap in memory, set in
`/etc/kdos/zram.conf`:

| Key | Meaning | Default |
|---|---|---|
| `size` | How much it may hold, as a percentage of RAM, 1 to 90 | `50` |
| `algorithm` | The compression | `zstd` |

`sudo service restart zram` applies a change.

**Kernel settings.** Put your own in a file such as `/etc/sysctl.d/60-local.conf`; the last file to set
a key wins, and `/etc/sysctl.conf` wins over them all. KDOS's are in `/usr/lib/sysctl.d/10-kdos.conf`.
Apply them with `sudo service restart sysctl`.

### Sharing a folder

In Dolphin, open the folder's **Properties → Share**. The first time, it takes you through three steps:

1. **Make Me a Group Member**, with an administrator's password. Log out and in again. That starts the
   Samba server, now and at every boot.
2. **Set Samba password**, which other machines sign in with.
3. **Fix Permissions**, so that the server can reach a folder inside your private home.

Then press **OK**, and open `smb` in [the firewall](#opening-a-service). If the tab says a name cannot be
converted to a SID, the server is not running: `sudo service start samba`. To keep it from starting, run
`sudo service disable samba`.

To open someone else's share, type `smb://server/share` in Dolphin. For a program that does not know
`smb://`, install `smb4k`, which mounts the share as a directory.

## Networking

Click the network icon in the tray, choose the network and type its password. Every kind of connection is
in System Settings → **Wi-Fi & Internet**.

### Getting online at a prompt

```sh
nmtui                                                # menus
nmcli device wifi list
nmcli --ask device wifi connect "<name>"             # asks for the password
nmcli device                                         # what is connected
nmcli radio wifi on
sudo service restart networkmanager                  # start over
```

If the Wi-Fi card is missing, it may need [firmware](#firmware). Until then, use a cable or a phone:

- **Android:** plug it in and turn on *USB tethering*.
- **iPhone or iPad:** turn on *Personal Hotspot* and *Allow Others to Join*, plug it in, unlock it and
  tap *Trust*. If nothing appears, plug it in again.

The phone connects by itself after a few seconds, as an Ethernet card.

**A hotel or café's sign-in page** does not open by itself on an installed machine. Open any `http://`
address in the browser. To be offered the page, turn on the check in the Welcome tour's **Privacy and
Network** page; it fetches `http://networkcheck.kde.org/` on each connection and every five minutes. Turn
[encrypted DNS](#encrypted-dns) off until you have signed in.

Changing the host name or the machine-wide DNS asks for an administrator's password.
`kdos hostname <name>` does the first.

### Encrypted DNS

The network you are on can read the name of every site you open. To hide the names from it, open System
Settings → Wi-Fi & Internet → **Encrypted DNS**, choose a service and press Apply. That service sees them
instead. It is off by default, and covers every account.

| Choice | Who answers |
|---|---|
| Off | The network you are on |
| Automatic | The fastest of the ones below |
| Quad9 | A Swiss foundation. Refuses names known to be malicious |
| Cloudflare | Cloudflare, United States |
| DNS4EU | Whalebone, for the European Union |

**It never falls back.** When the service cannot be reached, no name resolves. On a network that blocks
it, turn it Off on that page. Do not use `service stop` or `service disable` for this: every lookup would
still go to the stopped service.

`.local` names, the network's own private names, and a VPN's names still go to the network or the VPN. A
browser with its own encrypted DNS is not affected.

### VPNs and web sign-ins

Add a VPN in System Settings → Wi-Fi & Internet: OpenVPN, the AnyConnect, GlobalProtect, Fortinet, Pulse,
F5 and Array kinds through `openconnect`, or Cisco IPsec through `vpnc`. OpenVPN cannot use a hardware
token. For WireGuard:

```sh
nmcli connection import type wireguard file wg0.conf
nmcli connection up wg0
```

`sudo wg-quick up wg0` works too; `sudo wg-quick down wg0` ends it.

GTK programs answer a Windows (Negotiate) web sign-in with the Kerberos ticket from `kinit`. For NTLM
they ask for the password.

### Mobile broadband, DSL and Bluetooth

```sh
nmcli connection add type gsm ifname '*' apn <apn>
nmcli connection add type pppoe ifname ppp0 pppoe.parent <ethernet> username <user> password <password>
nmcli connection add type bluetooth bt-type panu bluetooth.bdaddr <phone>     # pair it first
```

`mmcli -m any` shows the modem. A USB modem that first appears as a small disk becomes a modem after about
ten seconds.

### An access point with hostapd

To share your connection for a while, use **Hotspot** in the network applet. For an access point that is
always there:

1. Run `sudo kdos update install hostapd`, and write `/etc/hostapd/hostapd.conf` from the
   `hostapd.conf.example` beside it.
2. Make NetworkManager leave the card alone, in a file in `/etc/NetworkManager/conf.d`:

   ```ini
   [keyfile]
   unmanaged-devices=interface-name:<interface>
   ```

3. Give the card an address, and run a `dnsmasq` of your own on it with `interface=`, `bind-interfaces`
   and `dhcp-range=`, from a script in `/etc/init.d`. Without `bind-interfaces` it fails, because
   NetworkManager's `dnsmasq` already uses the port.
4. Let the clients in with a [firewall file](#adding-your-own-rules) that accepts
   `udp dport { 53, 67 }` and `tcp dport 53` with `iifname "<interface>"`.
5. To give them the internet, do three more things: accept that interface in the `forward` chain, set
   `net.ipv4.ip_forward = 1` in `/etc/sysctl.d`, and add a `masquerade` rule in a `nat` chain. KDOS does
   the last two only for **Hotspot**.

### Syncing and serving on the network

Install each by its name first: `syncthing`, `mosh` or `caddy`.

| Program | Start it | Firewall name |
|---|---|---|
| Syncthing, folders kept in step | **File Sync** in the menu, or `kdos-syncthing`. Its page is `127.0.0.1:8384`. Closing the terminal stops it | `syncthing`, on both machines |
| mosh, a remote shell | `mosh <user>@<host>` from the other machine | `ssh` and `mosh` |
| Caddy, a web server | `caddy run --config /etc/caddy/Caddyfile`, which serves `kiwix-serve` over HTTPS on port 8443 | `caddy` |

A new Syncthing setup finds only machines on the same network. It uses no relay or outside server.

### Network interface names

An interface keeps its name between releases. On-board cards are `eno1`, a card in a numbered slot `ens4`,
other cards `enp3s0` or `wlp2s0`, USB adapters `enp0s20u1`, and a virtual machine's card `eth0`.

The kernel parameter `net.ifnames=0` keeps the kernel's names, and `net.naming_scheme=` chooses another
scheme, such as `v261`. After either, a connection tied to the old name stops working until you change it:

```sh
sudo nmcli connection modify "<profile>" connection.interface-name <new-name>
```

## The firewall

The firewall is on from before the network starts. It lets everything out, and lets in only replies,
pings, and the few announcements that finding printers and machines on the local network needs. Your
hotspot's clients, containers run as root and libvirt's virtual machines get through it to the network.

`kdos share` works without opening anything, from the local network only: UDP port 9999 and TCP ports 9009
to 9013.

### Opening a service

Use System Settings → **Firewall**, or:

```sh
kdos-power firewall list          # every name, and whether it is on
kdos-power firewall ssh on
kdos-power firewall ssh off
```

| Name | Opens | Name | Opens |
|---|---|---|---|
| `ssh` | TCP 22. Also starts or stops the server | `kdeconnect` | TCP and UDP 1714–1764 |
| `http`, `https` | TCP 80, TCP 443 | `syncthing` | TCP and UDP 22000, UDP 21027 |
| `smb` | TCP 445, shared folders | `vnc`, `rdp` | TCP 5900, TCP 3389, this desktop |
| `nfs` | TCP 2049 | `mosh` | UDP 60000–61000 |
| `ipp` | TCP 631, a shared printer | `mumble` | TCP and UDP 64738 |
| `kiwix` | TCP 8080 | `xmpp`, `irc` | TCP 5222; TCP 6667 and 6697 |
| `caddy` | TCP 8443 | `mail` | TCP 25, 143, 465, 587, 993 |
| `caldav` | TCP 5232 | `mqtt` | TCP 1883 and 8883 |
| `dlna` | TCP 8200, UDP 1900 | `nut`, `snmp` | TCP 3493; UDP 161 |
| `tryton` | TCP 8000 | `babel` | UDP 6696 |
| `xonotic` | UDP 26000 | | |

The command works for root and for members of `wheel`, **with no password**. The page asks for one.

When another machine tries to reach KDE Connect, a shared desktop or `kiwix-serve` that you are running, a
notification offers **Allow** or **Not on This Network**. Your answers are in `~/.local/state/kdos/fwask`.

### Adding your own rules

For any other port, make a file such as `/etc/nftables.d/60-local.nft`:

```text
table inet filter {
    chain input {
        tcp dport 3000 accept
    }
}
```

Use that table and chain name, and no `type … hook` line. Then check and apply it:

```sh
sudo nft -c -f /etc/nftables.conf     # check only
sudo service start nftables           # apply
```

A file with a mistake is refused whole, and the old rules stay. **`sudo service stop nftables` leaves the
machine with no firewall** until the next start. Do not edit `50-kdos-services.nft`: every change on the
Firewall page rewrites it.

## Hardware

```sh
kdos hardware        # every device, whether it works, and the firmware it lacks
```

### Firmware

If Wi-Fi, sound or graphics is missing, the device may need firmware:

```sh
kdos firmware sync --dry-run     # what this machine needs and has not got
sudo kdos firmware sync          # install it
sudo kdos firmware sync --all    # every vendor's
```

A notification offers the same after new hardware appears, and the installer does it when it has a
network. An installed machine starts with the firmware of most graphics, Wi-Fi and Bluetooth. What is most
often missing is for an NVIDIA RTX 50, a server network card, or a laptop whose speakers stay silent
while headphones work (`firmware-misc`).

**Wi-Fi channels** follow the country of your time zone. If 5 GHz networks are missing, set the zone;
`sudo iw reg set <CC>` tries a country until the next start.

### Microcode

Corrections for the processor are loaded at every start. `kdos doctor` says whether yours are in place.

### The device groups and the udev rules

If a program cannot open a serial adapter, a board, a radio or a scanner, run `kdos doctor`. It names the
device and the group you need. Join the group, then log out and in:

```sh
sudo usermod -aG dialout alice
```

`dialout` covers serial ports, debug probes and programmers, software radios, oscilloscopes and meters,
logic analysers, GPIO chips, security keys, cameras, scanners and phones. Label printers are `lpadmin`'s,
game controllers `input`'s, and a monitor's brightness line `video`'s. The rules are `70-kdos-*.rules` in
`/etc/udev/rules.d`.

- **Software radio.** Install the module for yours: `soapyrtlsdr`, `soapyhackrf`, `soapyairspy` or
  `soapybladerf`. `SoapySDRUtil --find` lists what is plugged in. A bladeRF needs its FPGA image from
  Nuand in `~/.config/Nuand/bladeRF/` or `/etc/Nuand/bladeRF/`. SDRplay receivers have no driver. An
  RTL2832U stick is kept for radio, not television, by `/etc/modprobe.d/kdos-sdr.conf`.
- **GPS.** A receiver that identifies itself starts `gpsd`. For one behind a generic serial chip, run
  `sudo gpsdctl add /dev/ttyUSB0`.
- **Drawing tablets** need no group. Set one up in System Settings → Drawing Tablet. A model it does not
  know works as a plain pointer. To add one, write a `.tablet` file in `/etc/libwacom`, then run
  `sudo libwacom-update-db --skip-systemd-hwdb-update` and `sudo udevadm hwdb --update`.
- **3D mice** need `sudo kdos update install spacenavd`. Sensitivity and axes are set in `/etc/spnavrc`;
  start from `/etc/spnavrc.example`.
- **Fans and temperatures.** `sensors` shows them. To load a driver at boot, name it in a file in
  `/etc/modules-load.d`.

### Bluetooth

Use the tray icon to connect, and System Settings → **Bluetooth** to pair. `bluetoothctl` does both in a
terminal. If Bluetooth is missing, try `sudo service restart bluetooth`.

### Thunderbolt, phones, smart cards and firmware updates

**A Thunderbolt dock** whose ports stay dead has to be allowed once, in System Settings → Thunderbolt or
with `boltctl list` and `boltctl enroll <uuid>`. After that it works by itself.

**Firmware updates** for SSDs, docks and the BIOS are on Discover's Updates page, or:

```sh
fwupdmgr get-updates
fwupdmgr update
```

The list is the one the KDOS release was made with. For a newer one:

```sh
sudo fwupdmgr enable-remote lvfs
sudo fwupdmgr refresh
```

A BIOS update is applied at the next start. A live session offers only updates for USB devices.

**Phones.** Unlock the phone, choose file transfer on it, and open it from the Device Notifier. To give
it a directory that any program can read, install `android-file-transfer` and
run `aft-mtp-mount ~/Phone`; `fusermount3 -u ~/Phone` ends that. Without a cable, use KDE Connect.

**Smart cards.** Install `opensc`, and `ccid` for a USB reader. Then run `sudo service restart pcscd`,
because `pcscd` reads its drivers only when it starts. `pkcs11-tool --list-slots` says whether the card is
seen. SSH uses it with `ssh -I /usr/lib/opensc-pkcs11.so <host>`. To hide a reader, use
`/etc/default/pcscd`, and restart `pcscd` again.

## Printing

Add a printer in System Settings → **Printers**. A printer on the network or on USB is often there
already. Managing printers needs the group `lpadmin`. From a terminal:

```sh
lpinfo -v                                        # the printers CUPS can reach
lpadmin -p <name> -v <uri> -m everywhere -E      # add one that needs no driver
lpstat -p -d                                     # the queues, and the default
```

A printer that speaks IPP Everywhere, as most recent ones do, needs no driver. For the others:

- Install the driver for its maker, then add the printer: `hplip` for HP, `gutenprint` for many inkjets,
  `brlaser` for Brother lasers, `splix` for Samsung lasers, `epson-inkjet-printer-escpr` for older Epson
  inkjets, or `foomatic-db` for the rest. For example, `sudo kdos update install hplip`.
- For many small HP LaserJets, install `foo2zjs` instead and choose the driver named
  "Foomatic/foo2…", not the one that "requires proprietary plugin". Some models need
  [a file from HP](../06-reference/known-gaps.md#hp-printers-and-scanners-that-need-hps-closed-plug-in).

To share a printer, open `ipp` in [the firewall](#opening-a-service). To turn printing off, and with it
scanners that use IPP over USB:

```sh
sudo service disable cups
sudo service stop cups
```

`enable` and `start` turn it on again.

## Media, colour and time

**Time.** Set the zone, the clock and network time in System Settings → **Date & Time**, which asks for an
administrator. `kdos timezone` changes the zone alone, with no password for the person at the machine:

```sh
kdos timezone Europe/Berlin
kdos hostname
kdos locale
kdos keymap
```

Without a value, each prints the setting. A program that was already running may keep the old zone until
it restarts.

**Hardware video decoding** needs nothing set up. `vainfo` lists what the graphics card decodes. Without
a driver, players use the processor and do not say so.

**OpenCL** on Intel and AMD cards needs `sudo kdos update install mesa-opencl`. Intel Quick Sync
(Tiger Lake and newer) needs `vpl-gpu-rt` and `intel-media-driver`, and
[only GStreamer uses it](../06-reference/known-gaps.md#intel-quick-sync-reaches-gstreamer-alone).

**A virtual camera.** OBS Studio's **Start Virtual Camera** makes one. By hand:

```sh
sudo modprobe v4l2loopback exclusive_caps=1 card_label="Virtual Camera"
```

`v4l2loopback-ctl`, from `v4l2loopback-utils`, adds, lists and removes more of them.

**Discs.** `mpv dvd://`, `mpv bd://` and `mpv cdda://` play a disc, and `cd-paranoia` copies an audio CD.
Encrypted DVDs play; [encrypted Blu-rays do
not](../06-reference/known-gaps.md#encrypted-blu-ray-discs-do-not-play).

## Keeping it current

KDOS updates as a whole. A machine has two copies of the system, called
[slots](../06-reference/glossary.md#root-slot). An update is written into the copy you are not running, so
you keep working, and the next restart tries it.

**From the desktop:** open Discover's **Updates** page, press **Refresh**, then **Update**, then
**Restart**. At a prompt:

```sh
sudo kdos update fetch            # what the newest release is; downloads no packages
kdos update check                 # what is behind, and the last problem
sudo kdos update apply --mount    # download it and write it into the other slot
sudo reboot
kdos update notes                 # the release notes, and the configuration files to look at
```

Nothing looks for a new release by itself. Discover asks when you open it, at most once an hour. Every file
is checked against the release's signature, and an older release than yours is refused. With no network,
`--from DIR` on `fetch` reads a stick that holds the release's files. System Settings → System Versions sets
where updates come from.

The programs you added are installed in the new version as well. You can update to this release from
KDOS 0.4; install it afresh over anything older.

**A machine with one slot** has nothing to go back to. `sudo kdos update apply` updates the running system.

### Going back to the other slot

A version that does not start, or whose desktop does not come up, goes back by itself at the next start.
To go back yourself:

- System Settings → **System Versions** → *Start This Version Next Time*;
- or choose the other slot in the boot menu;
- or, on a console (`Ctrl+Alt+F2`):

```sh
kdos-bootctl status               # both slots, and which one runs
sudo kdos-bootctl try b           # start slot b next time
sudo reboot
```

Your files and the shared data below stay as they are. Accounts, passwords and settings are the ones that
slot had. **The next update is written over the slot you left.**

**If the login screen still appears**, a broken version counts as good after a minute. Go back yourself in
that case.

**An update that stopped part way** is never started. Run `sudo kdos update apply --mount` to write it
again.

### What an update keeps

| What | What happens to it |
|---|---|
| Your home directory | Shared by both slots |
| `/opt`, `/srv`, and the data of servers, root's containers and virtual machines in `/var/lib` | Shared by both slots, through `/home/.kdos/data`. `/usr/share/kdos/shared-data` lists them |
| Files you put in `/usr/local` | Copied. If the release has a file of that name, yours becomes `NAME.kdos-kept` |
| A configuration file you edited | Yours stays. The new default is beside it as `<file>.kdos-new`, hidden in a directory ending in `.d` |
| A configuration file you did not edit | Takes the new default |
| Accounts, network connections, Bluetooth pairings, crontabs and programs you added | Copied |
| A configuration file you deleted | Comes back. A service you enabled stays enabled |
| Anything else in `/var` | Stays in the old slot, and the next update erases it |

To bring another path along, add a line `carry = /path` to `/etc/kdos/update.conf`.

The first start after an update copies the shared data, and can take a minute or two longer. Shared data
does not go back with a slot. A file that was in its way is kept in `/home/.kdos/data/.kept/`, which
nothing empties.

If an update refuses because the other slot alone holds files of yours, copy them out first:

```sh
sudo kdos-bootctl carry-data --rescue
```

`sudo kdos update apply --mount --drop-data` **erases** them instead.

### After an update

```sh
kdos restarts          # programs still running the old code
kdos cve               # installed versions with known vulnerabilities; uses no network
kdos app update --all  # the box apps, which are updated apart from the system
```

`kdos cve` exits 1 when a fix is missing. A package it counts as *unknown* is not known to be safe.

[Updating](../../kfs/16-wiki/updating.md) has the steps in detail, and
[The kdos command](../04-programs/kdos-command.md) every option.

### Installing host software

Programs are installed from Discover or with `kdos update install`; see
[Applications](applications.md#native-applications). These extras are for an administrator:

```sh
sudo kdos update install --pending                   # the groups chosen in the installer
sudo kdos update install --root /mnt/other gimp      # into a system that is not running
sudo kdos update install build-tools                 # a compiler, and the C library's headers
sudo kdos update install --dev zlib                  # a library's headers, to build against
sudo kdos update install --dev --deps qt6-qtbase     # and the headers it needs itself
```

Packages are installed without their headers, static libraries, developer manuals and `/usr/share/doc`
files, which `--dev` brings back. `kpkg facets --list <port>` says what was left out.

A build needs room in `/var/cache/kpkg/work`, and is refused when there is too little. One you stop with
`Ctrl+C` leaves its files there; delete `/var/cache/kpkg/work/<port>`.

Every recipe is under `/ports`. To use a checkout of your own, set `PORT_REPO` in
[`/etc/kpkg.conf`](../06-reference/configuration.md).

### Licences and source code

[About KDOS](../04-programs/kdos-settings.md#about-kdos), in the application menu, lists every installed
package with its licence. `kpkg info <port>` prints one package's, and the text is in
`/usr/share/licenses/<port>/`.
`/usr/share/kdos/SOURCES` says where the source of everything installed is.

## Diagnosing

```sh
kdos doctor              # checks the hardware, the session, boxes and services
sudo kdos doctor         # also whether the shipped password is still in use
kdos hardware            # every device, and whether it works
kdos status              # what this machine is and what it runs
kdos why <thing>         # what provides a file or a program
service list
```

Each line of the report is `ok`, `warn` or `skip`. Read the `warn` lines first. `skip` means it could
not be checked here. The command exits 0 when nothing warned. System Settings → **Health** shows the same.

If the lock screen refuses the right password, log in on `tty2` and run `kdos doctor`.

### Logs

```sh
sudo less /var/log/messages
sudo tail -f /var/log/messages      # as it is written
dmesg                               # the kernel, including the start
```

| Where | What |
|---|---|
| `/var/log/messages` | Everything but logins |
| `/var/log/auth.log` | Logins, `sudo` and password prompts |
| `/var/log/kern.log` | The kernel |
| `/var/log/cron` | Your crontab jobs and their output |
| `/run/kdos-init.<name>.log` | What a service's script said at boot |
| `/run/kdos-svc.<name>.log` | What a service says while it runs |
| `/run/kdos-fsck.log` | The disk check at boot |
| `/var/log/sddm.log` | The login screen |
| `~/.local/share/sddm/wayland-session.log` | Your desktop session |
| `/var/log/kdos-build/<port>.log` | A build that Discover started |
| `/var/log/kinstall.log` | The installer |

Members of `wheel` read the first three without `sudo`, in KSystemLog too. Each file is closed at 1 MB, and
six older ones are kept as `messages.0` and `messages.1.gz` to `messages.5.gz`; read those with `zless`.

## Copying and rebuilding the medium

### kdos clone

This copies the stick you started from onto another, and reads it back to check it:

```sh
sudo kdos clone                              # the devices it would write to
sudo kdos clone /dev/sdb
sudo kdos clone --source kdos.iso /dev/sdb   # on an installed machine, from an image file
```

**Everything on the target is erased.** You confirm by typing the device's name. It refuses the stick you
started from, a disk that is mounted or in `/etc/fstab`, and one that is too small.

It first tests whether the stick really has the size it claims, which takes minutes. `--no-probe` skips
that, `--no-verify` skips the check at the end, and `-y` skips the question.

### kdos rebuild

This builds KDOS on a running KDOS machine, with no network. It needs a source tree with every source in
it: a stick made with `make build KDOS_ISO_SOURCES=1` carries one.

```sh
sudo kdos rebuild --dry-run /mnt/disk/work        # only check
sudo kdos rebuild /mnt/disk/work
sudo kdos rebuild --iso-only /mnt/disk/work       # only the image
sudo env KDOS_SOURCES=<dir> kdos rebuild /mnt/disk/work
```

The work directory needs about 25 GB on a real disk, not the live medium's memory, and a compiler must be
installed. [It has not been run to the
end](../06-reference/known-gaps.md#an-offline-kdos-rebuild-from-the-medium-has-not-been-run-to-the-end).

## Tuning for this machine

`kdos march` measures whether a port runs faster when it is compiled for your processor:

```sh
kdos march probe              # the instruction set levels this processor has
sudo kdos march run lz4       # build it both ways and measure
kdos march report             # the results so far
```

It changes nothing that is installed. To use a faster build, see [Measuring a port with kdos
march](../../kfs/16-wiki/local-rebuilds-and-march.md#measuring-a-port-with-kdos-march).

## Backups

Open System Settings → System → **Backups**, and make a plan: what to back up, where to, and when. A plan
on an external drive runs when you plug the drive in. Choose the **restic** type for encrypted backups that
keep older versions. If you tell it to remove old ones, it keeps every snapshot of the last two days, one a
day for a month, one a week for six months, one a month for two years, and one a year after that.

**Keep the repository's password somewhere else too.** Nobody can open the backup without it.

To get a file back, type `restic:/` in Dolphin, or at a prompt:

```sh
restic -r <repo> --password-file <file> snapshots
restic -r <repo> --password-file <file> restore latest --target <dir> --include <path>
```

### A backup from a configuration file

1. Make the repository with `restic -r <repo> init`.
2. Put its password, alone, in `~/.config/kdos/backup.pass`, and run
   `chmod 600 ~/.config/kdos/backup.pass`. The backup refuses a file that others can read.
3. Write `~/.config/kdos/backup.conf`, with full paths, since `~` is not understood there. It takes up to
   eight `include` and eight `exclude` lines:

   ```ini
   repo = /run/media/alice/disk/backup
   include = /home/alice
   exclude = *.iso
   ```

4. Run `kdos backup run`, and check that it works.
5. For a backup every night at 03:40, uncomment the line in `~/.config/kdos/timers.d/10-backup.timer`.

`password-file =` names another password file. The command exits with restic's status: 3 when some files
could not be read, 10 for no repository, 11 for a locked one and 12 for a wrong password. 1 means its own
configuration is incomplete.

## Mail

On the desktop, use Thunderbird or KMail. This section is for mail in a terminal. Install the programs:

```sh
sudo kdos update install aerc      # brings notmuch
sudo kdos update install isync     # mbsync
sudo kdos update install msmtp
sudo kdos update install pass
```

Fill in three files, each with examples inside:

| File | For |
|---|---|
| `~/.mbsyncrc` | The incoming (IMAP) server |
| `~/.msmtprc` | The outgoing (SMTP) server |
| `~/.config/notmuch/default/config` | Your own address |

Then:

```sh
notmuch new       # fetch the mail into ~/Mail and index it
aerc              # read and write; the first start asks for your account
```

Keep both server files at mode 600. Keep passwords out of them: the examples read them from
[`pass`](#passwords-and-one-time-codes).

### Rendering attachments

`aerc` shows web pages, PDF files, pictures, invitations and `.docx` files as text. A mail's web page is
drawn with no network, so a tracking picture reports nothing. The programs it uses are in the `[filters]`
part of `~/.config/aerc/aerc.conf`.

### OAuth

Some providers want a sign-in token in place of a password. Install `pizauth`, which gets one and keeps it
fresh. For `mbsync`:

```text
IMAPAccount work
AuthMechs XOAUTH2
PassCmd   "pizauth show work"
```

`mbsync` [does not know
OAUTHBEARER](../06-reference/known-gaps.md#mbsync-has-xoauth2-but-not-oauthbearer-and-no-synchroniser-has-met-a-server).
With a provider that offers only that, use `aerc` and `msmtp` without `mbsync`.

## Passwords and one-time codes

Programs keep their secrets in KWallet, which your login password opens. Look inside with KWalletManager.
If you change your login password, the wallet may ask for the old one. For a KeePass
database, install `keepassxc`.

`pass` keeps passwords at a prompt, one encrypted file for each. Install it with
`sudo kdos update install pass-otp`. It also makes six-digit codes from the `otpauth://` link in a site's
QR code. `pass` locks its files with a GnuPG key, so make one the first time, and name it to `pass init` by
the address you gave it:

```sh
gpg --full-generate-key             # once
pass init you@example.org           # once
pass insert site/example
pass show site/example
pass otp insert site/example        # paste the link
pass otp -c site/example            # copy the code for now
```

A copied code stays out of the clipboard history, and leaves the clipboard after 45 seconds.

## Calendar and contacts

On the desktop, use Thunderbird, KOrganizer, Merkuro or KAddressBook. In a terminal:

```sh
sudo kdos update install khal
sudo kdos update install khard
khal list today 7d
khal import invite.ics
ikhal                       # full screen; also Meta+Shift+C
khard list
```

They keep plain files in `~/.local/share/calendars` and `~/.local/share/addressbooks`. A new directory
under the first is a new calendar. Leave `~/.local/share/contacts` alone: it is KDE's.

To sync with a server, install `vdirsyncer` and edit `~/.config/vdirsyncer/config`, choosing which side wins
a conflict. Then run `vdirsyncer discover` once, and `vdirsyncer sync` whenever you like.

## Finding a file by name

```sh
plocate invoice          # names in your home directory
kdos-updatedb            # build the index again now
```

The index is your own, covers your home directory only, and is rebuilt each night at 03:05.

## Language

**KDOS is in English only.** Menus, messages and manuals have no translations, and setting `LANG` to
another language changes none of them. You can read, write and type other languages.

Dates, numbers, currency and paper size are set in System Settings → **Region & Language**, for each
account, from the next login. `/etc/locale.conf` gives the start value to new accounts.

**Fonts.** Every script of Europe, the Middle East, India and Southeast Asia is drawn, and so are emoji.
Chinese, Japanese and Korean are drawn in [one weight and one
form](../06-reference/known-gaps.md#chinese-japanese-and-korean-text-has-one-weight-and-one-form-on-the-base).
For proper fonts, install a language group below, or `noto-cjk` alone.

## Input methods

For a language that fits on a keyboard, add its layout in System Settings → Keyboard. `Meta+Alt+K`
switches layouts.

For the others, KDOS has `fcitx5`. Hindi, Tamil, Bengali, Thai and many more are on every machine. Install
the rest:

```sh
sudo kdos update install lang-zh   # Chinese: pinyin and tables, with fonts
sudo kdos update install lang-ja   # Japanese: Anthy, with fonts
sudo kdos update install lang-ko   # Korean: Hangul, with fonts
sudo kdos update install lang-in   # more Indic tables, and Sinhala
```

`fcitx5-unikey` (Vietnamese), `fcitx5-rime`, `fcitx5-chewing` and `fcitx5-table-extra` (Chinese) are
installed by name, without fonts.

Then add the method:

1. Log out and in again.
2. Open System Settings → **Input Method** → **Add Input Method…**.
3. **Untick Only Show Current Language.** With it ticked, the list shows only English.
4. Choose the method, then **Add** and **Apply**.

`Ctrl+Space` turns it on and off. Press `Space` again with `Ctrl` held to step through several.

When two language groups are installed, shared characters take the Japanese form first, then the Korean,
then the Chinese.

## See also

- [Configuration](../06-reference/configuration.md): every file and key
- [The kdos command](../04-programs/kdos-command.md): every command and option
- [KDOS settings pages](../04-programs/kdos-settings.md): Firewall, Health and System Versions
- [Boot and init](../03-architecture/boot-and-init.md): what happens at a start
- [Security model](../03-architecture/security-model.md): what is protected, and from whom
- [Installation](installation.md): what the installer set up
- [Known gaps](../06-reference/known-gaps.md): what does not exist

<!-- book-nav -->
---

*Part II — Using KDOS, chapter 10.* Previous: [9. Theming](theming.md) · [Contents](../README.md) · Next: [11. Accessibility](accessibility.md)
