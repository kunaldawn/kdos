#!/usr/bin/env python3
# ██╗  ██╗██████╗  ██████╗ ███████╗
# ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
# █████╔╝ ██║  ██║██║   ██║███████╗
# ██╔═██╗ ██║  ██║██║   ██║╚════██║
# ██║  ██╗██████╔╝╚██████╔╝███████║
# ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
# ---------------------------------
#   hwcheck — `kdos hardware` says "works" only of what it measured
# ---------------------------------
#
#     hwcheck.py KDOS-TOOLS SCRATCH-DIR
#
# Each case is a machine written under SCRATCH-DIR: /sys, /proc/net, the
# kernel log, a module tree, the firmware map and the package database, all
# read through $KDOS_FIRMWARE_SYSROOT, with a `modinfo` stand-in on $PATH.
# The verdict of each device is compared, and the state it rests on is what
# differs between two cases: an interface that is up, down, switched off or
# absent; a controller that gave an address or none; a card with streams or
# without. Exit 1 when any case fails.
# ---------------------------------

import json
import os
import shutil
import subprocess
import sys

KVER = "9.9.9-fixture"
MODS = {
    # module: (its path, its aliases, the firmware it lists)
    "iwlwifi": ("drivers/net/wireless/intel/iwlwifi/iwlwifi.ko",
                ["pci:v00008086d000051F0sv*"], ["iwlwifi-so-89.ucode"]),
    "mwifiex_pcie": ("drivers/net/wireless/marvell/mwifiex/mwifiex_pcie.ko",
                     ["pci:v000011ABd00002B38sv*"], ["mrvl/pcie8897.bin"]),
    "rt2800usb": ("drivers/net/wireless/ralink/rt2x00/rt2800usb.ko.zst",
                  ["usb:v148Fp5370d*"], ["rt2870.bin"]),
    "e1000e": ("drivers/net/ethernet/intel/e1000e/e1000e.ko",
               ["pci:v00008086d000010D3sv*"], []),
    "r8169": ("drivers/net/ethernet/realtek/r8169.ko",
              ["pci:v000010ECd00008168sv*"], ["rtl_nic/rtl8168h-2.fw"]),
    "nouveau": ("drivers/gpu/drm/nouveau/nouveau.ko",
                ["pci:v000010DEd*sv*sd*bc03sc*i*"], ["nvidia/tu102/gsp.bin"]),
    "bochs": ("drivers/gpu/drm/tiny/bochs.ko",
              ["pci:v00001234d00001111sv*"], []),
    "snd_hda_intel": ("sound/hda/controllers/snd-hda-intel.ko",
                      ["pci:v00008086d0000A348sv*"], []),
    "snd_usb_audio": ("sound/usb/snd-usb-audio.ko",
                      ["usb:v*p*d*dc*dsc*dp*ic01isc01ip*in*"], []),
    "uvcvideo": ("drivers/media/usb/uvc/uvcvideo.ko",
                 ["usb:v*p*d*dc*dsc*dp*ic0Eisc01ip*in*"], []),
    "intel_ipu6": ("drivers/media/pci/intel/ipu6/intel-ipu6.ko",
                   ["pci:v00008086d0000465Dsv*"], []),
    "btusb": ("drivers/bluetooth/btusb.ko",
              ["usb:v*p*d*dc*dsc*dp*icE0isc01ip01in*"], []),
    "nvme": ("drivers/nvme/host/nvme.ko", ["pci:v*d*sv*sd*bc01sc08i02*"], []),
    "ite_cir": ("drivers/media/rc/ite-cir.ko",
                ["usb:v0471p0815d*"], []),
    "i2c_hid_acpi": ("drivers/hid/i2c-hid/i2c-hid-acpi.ko",
                     ["acpi*:PNP0C50:*"], []),
}
MAP = """firmware-intel iwlwifi-so-89.ucode
firmware-intel iwlwifi-so-90.ucode
firmware-misc mrvl/pcie8897.bin
firmware-misc rt2870.bin
firmware-misc cirrus/cs35l41.bin
firmware-nvidia nvidia/tu102/gsp.bin
firmware-realtek rtl_nic/rtl8168h-2.fw
"""
PCI_IDS = """# a comment
10de  NVIDIA Corporation
\t1f95  TU117M [GeForce GTX 1650 Ti Mobile]
8086  Intel Corporation
\t10d3  82574L Gigabit Network Connection
\t51f0  Alder Lake-P PCH CNVi WiFi
\t\t8086 0094  Wi-Fi 6E AX211 160MHz
"""
FPRINT = """# Supported by libfprint driver elan
usb:v04F3p0C4B*
 ID_AUTOSUSPEND=1

# Known unsupported devices
usb:v27C6p538D*
"""

fails = 0


def expect(ok, what):
    global fails
    if not ok:
        fails += 1
        print("  FAIL  %s" % what)


class Machine:
    def __init__(self, scratch, name, installed=("firmware-intel",
                                                 "firmware-realtek")):
        self.root = os.path.join(scratch, name)
        shutil.rmtree(self.root, ignore_errors=True)
        m = "lib/modules/%s/" % KVER
        self.put(m + "modules.dep", "".join(
            "kernel/%s:\n" % v[0] for v in MODS.values()))
        self.put(m + "modules.alias", "".join(
            "alias %s %s\n" % (a, k) for k, v in MODS.items() for a in v[1]))
        for k, v in MODS.items():
            self.put("modinfo/" + k, "".join(f + "\n" for f in v[2]))
        self.put("usr/share/kdos/firmware-map", MAP)
        self.put("usr/share/hwdata/pci.ids", PCI_IDS)
        self.put("usr/share/hwdata/usb.ids", "")
        self.put("usr/lib/udev/hwdb.d/60-autosuspend-libfprint-2.hwdb", FPRINT)
        for p in installed:
            self.put("var/lib/kpkg/db/" + p, "1 1\n")
        self.put("lib/firmware/iwlwifi-so-89.ucode", "x")
        self.put("dev/kmsg", "")
        self.put("bin/modinfo", "#!/bin/sh\nfor m; do :; done\n"
                 "cat \"%s/modinfo/$m\"\n" % self.root)
        os.chmod(os.path.join(self.root, "bin/modinfo"), 0o755)

    def put(self, path, text):
        p = os.path.join(self.root, path)
        os.makedirs(os.path.dirname(p), exist_ok=True)
        with open(p, "w") as f:
            f.write(text)

    def drop(self, path):
        os.unlink(os.path.join(self.root, path))

    def bind(self, dir, driver):
        drv = "sys/drivers/" + driver
        os.makedirs(os.path.join(self.root, "sys/module", driver), exist_ok=True)
        os.makedirs(os.path.join(self.root, drv), exist_ok=True)
        link = os.path.join(self.root, drv, "module")
        if not os.path.islink(link):
            os.symlink("../../module/" + driver, link)
        os.symlink(os.path.join(self.root, drv),
                   os.path.join(self.root, dir, "driver"))

    def pci(self, id, ven, dev, cls, driver=None):
        d = "sys/bus/pci/devices/0000:%s" % id
        self.put(d + "/vendor", "0x%04x\n" % ven)
        self.put(d + "/device", "0x%04x\n" % dev)
        self.put(d + "/class", "0x%06x\n" % cls)
        self.put(d + "/modalias", "pci:v%08Xd%08Xsv00000000sd00000000"
                 "bc%02Xsc%02Xi%02X\n" % (ven, dev, cls >> 16, cls >> 8 & 255,
                                          cls & 255))
        if driver:
            self.bind(d, driver)
        return d

    def usb(self, id, ven, dev, product, ifaces, cls=0):
        d = "sys/bus/usb/devices/" + id
        self.put(d + "/idVendor", "%04x\n" % ven)
        self.put(d + "/idProduct", "%04x\n" % dev)
        self.put(d + "/bDeviceClass", "%02x\n" % cls)
        self.put(d + "/product", product + "\n")
        for n, (c, sc, pr, driver) in enumerate(ifaces):
            i = "%s/%s:1.%d" % (d, id, n)
            self.put(i + "/bInterfaceClass", "%02x\n" % c)
            self.put(i + "/bInterfaceSubClass", "%02x\n" % sc)
            self.put(i + "/bInterfaceProtocol", "%02x\n" % pr)
            self.put(i + "/modalias", "usb:v%04Xp%04Xd0001dc00dsc00dp00"
                     "ic%02Xisc%02Xip%02Xin%02X\n" % (ven, dev, c, sc, pr, n))
            if driver:
                self.bind(i, driver)
        return d

    def beneath(self, bridge, d):
        """Moves a device under another, its place on the bus a link to it,
        as sysfs has them."""
        name = os.path.basename(d)
        os.rename(os.path.join(self.root, d),
                  os.path.join(self.root, bridge, name))
        os.symlink(os.path.join(self.root, bridge, name),
                   os.path.join(self.root, d))

    def net(self, d, name, up=True, wireless=False, carrier=None):
        self.put("%s/net/%s/flags" % (d, name), "0x100%d\n" % (3 if up else 2))
        if wireless:
            self.put("%s/net/%s/phy80211/name" % (d, name), "phy0\n")
        if carrier is not None:
            self.put("%s/net/%s/carrier" % (d, name), "%d\n" % carrier)

    def rfkill(self, d, soft=0, hard=0):
        self.put(d + "/soft", "%d\n" % soft)
        self.put(d + "/hard", "%d\n" % hard)

    def log(self, *lines):
        self.put("dev/kmsg", "".join("4,1,1,-;%s\n" % l for l in lines))

    def run(self, *args):
        env = dict(os.environ, KDOS_FIRMWARE_SYSROOT=self.root,
                   KDOS_FIRMWARE_KVER=KVER,
                   PATH=os.path.join(self.root, "bin") + ":" +
                   os.environ["PATH"])
        return subprocess.run([TOOLS, "kdos", "hardware"] + list(args),
                              env=env, capture_output=True, text=True)

    def report(self, *args):
        r = self.run("--json", *args)
        expect(r.returncode == 0, "%s: exit %d: %s"
               % (self.root, r.returncode, r.stderr))
        return json.loads(r.stdout)

    def one(self, kind):
        d = [x for x in self.report()["devices"] if x["kind"] == kind]
        expect(len(d) == 1, "%s: %d %s rows, not 1" % (self.root, len(d), kind))
        return d[0] if d else {"verdict": None, "detail": "", "port": None,
                               "name": "", "level": None, "driver": None}


def verdict(d, want, what, port=None, level=None, say=None):
    expect(d["verdict"] == want, "%s is %r, not %r: %s"
           % (what, d["verdict"], want, d["detail"]))
    expect(d["port"] == port, "%s names port %r, not %r"
           % (what, d["port"], port))
    if level:
        expect(d["level"] == level, "%s is drawn as %r" % (what, d["level"]))
    if say:
        expect(say in d["detail"], "%s says %r, without %r"
               % (what, d["detail"], say))


def wifi(s):
    def ax211(name, **kw):
        m = Machine(s, name, **kw)
        return m, m.pci("00:14.3", 0x8086, 0x51f0, 0x028000, "iwlwifi")

    m, d = ax211("wifi-up")
    m.net(d, "wlan0", wireless=True)
    m.rfkill(d + "/ieee80211/phy0/rfkill0")
    # A newer firmware tried before the one it has is not a missing one.
    m.log("iwlwifi 0000:00:14.3: Direct firmware load for "
          "iwlwifi-so-90.ucode failed with error -2")
    r = m.one("wifi")
    verdict(r, "works", "a wireless interface that is up", level="ok")
    expect(r["name"] == "Intel Alder Lake-P PCH CNVi WiFi",
           "the card is named %r" % r["name"])
    expect(r["driver"] == "iwlwifi" and r["ids"] == "8086:51f0",
           "the card's driver and ids are %r %r" % (r["driver"], r["ids"]))

    m, d = ax211("wifi-down")
    m.net(d, "wlan0", up=False, wireless=True)
    verdict(m.one("wifi"), "unchecked", "an interface that is down",
            level="skip")
    for name, kw, word in (("wifi-soft", {"soft": 1}, "system tray"),
                           ("wifi-hard", {"hard": 1}, "key")):
        m, d = ax211(name)
        m.net(d, "wlan0", wireless=True)
        m.rfkill(d + "/ieee80211/phy0/rfkill0", **kw)
        verdict(m.one("wifi"), "off", "a blocked radio (%s)" % name,
                level="note", say=word)
    m, d = ax211("wifi-none")
    verdict(m.one("wifi"), "fault", "a bound driver with no interface",
            level="warn")

    m = Machine(s, "wifi-firmware")
    m.pci("01:00.0", 0x11ab, 0x2b38, 0x028000, "mwifiex_pcie")
    r = m.report()
    verdict(r["devices"][0], "firmware", "a card whose port is not installed",
            port="firmware-misc")
    expect(not r["network"] and "USB tethering" in r["advice"] and
           "Ethernet" in r["advice"] and "firmware-misc" in r["advice"],
           "no network, and the advice is %r" % r["advice"])
    m.put("proc/net/route", "Iface\tDestination\tGateway\tFlags\n"
          "eth0\t00000000\t0100A8C0\t0003\t0\t0\t100\t00000000\t0\t0\t0\n")
    r = m.report()
    expect(r["network"] and "tethering" not in r["advice"] and
           "kdos firmware sync" in r["advice"],
           "with a network the advice is %r" % r["advice"])
    m.put("proc/net/route", "")
    m.put("proc/net/ipv6_route", "0" * 32 + " 00 " + "0" * 32 + " 00 " +
          "0" * 32 + " ffffffff 00000001 00000000 00200201     eth0\n")
    expect(not m.report()["network"],
           "the unreachable IPv6 default counts as a network")
    m.put("var/lib/kpkg/db/firmware-misc", "1 1\n")
    m.put("lib/firmware/mrvl/pcie8897.bin.zst", "x")
    verdict(m.one("wifi"), "fault", "the same card with its firmware there")
    expect(m.report()["advice"] is None, "advice with no firmware missing")

    # rt2800usb makes its interface before it asks for firmware.
    m = Machine(s, "wifi-late")
    d = m.usb("1-4", 0x148f, 0x5370, "802.11 n WLAN",
              [(0xff, 0xff, 0xff, "rt2800usb")])
    m.net(d + "/1-4:1.0", "wlan0", wireless=True)
    verdict(m.one("wifi"), "works", "a USB radio")
    m.log("ieee80211 phy0: rt2x00lib_request_firmware: Info",
          "rt2800usb 1-4:1.0: Direct firmware load for rt2870.bin "
          "failed with error -2")
    verdict(m.one("wifi"), "firmware", "an interface whose firmware failed",
            port="firmware-misc", say="rt2870.bin")

    # The bridge and the USB controller over a device are not what lacks its
    # firmware, nor is the other half of a stick that holds two radios.
    m = Machine(s, "wifi-beneath")
    m.beneath(m.pci("00:1c.0", 0x8086, 0xa110, 0x060400, "pcieport"),
              m.pci("01:00.0", 0x11ab, 0x2b38, 0x028000, "mwifiex_pcie"))
    d = m.usb("1-4", 0x148f, 0x5370, "Two radios",
              [(0xe0, 1, 1, "btusb"), (0xff, 0xff, 0xff, "rt2800usb")])
    m.net(d + "/1-4:1.1", "wlan1", wireless=True)
    m.put(d + "/1-4:1.0/bluetooth/hci0/uevent", "")
    m.put("hci/hci0", "00:00:00:00:00:00\n")
    m.beneath(m.pci("00:14.0", 0x8086, 0xa12f, 0x0c0330, "xhci_hcd"), d)
    m.log("mwifiex_pcie 0000:01:00.0: Direct firmware load for "
          "mrvl/pcie8897.bin failed with error -2",
          "bluetooth hci0: Direct firmware load for cirrus/cs35l41.bin "
          "failed with error -2")
    v = [(x["id"], x["kind"], x["verdict"]) for x in m.report()["devices"]]
    expect(v == [("0000:01:00.0", "wifi", "firmware"),
                 ("1-4", "wifi", "works"),
                 ("1-4", "bluetooth", "firmware")],
           "devices behind a bridge and a controller: %r" % v)

    # The switch of a radio that has left its bus.
    m = Machine(s, "wifi-gone")
    m.pci("00:00.0", 0x8086, 0x4601, 0x060000)
    m.put("sys/class/rfkill/rfkill0/type", "wlan\n")
    m.put("sys/class/rfkill/rfkill0/name", "ideapad_wlan\n")
    m.rfkill("sys/class/rfkill/rfkill0", hard=1)
    verdict(m.one("wifi"), "off", "a laptop's own switch")


def wired(s):
    m = Machine(s, "blacklisted")
    d = m.pci("02:00.0", 0x8086, 0x10d3, 0x020000)
    verdict(m.one("ethernet"), "no-driver", "a card whose module is blocked",
            level="warn", say="e1000e")
    m.bind(d, "e1000e")
    m.net(d, "eth0", carrier=0)
    verdict(m.one("ethernet"), "works", "the same card bound",
            say="no cable")
    m = Machine(s, "unknown")
    m.pci("02:00.0", 0x1de1, 0x0001, 0x020000)
    r = m.one("ethernet")
    verdict(r, "no-driver", "a card no driver claims", say=KVER)
    expect(r["name"] == "pci 1de1:0001", "an unnamed card is %r" % r["name"])
    # A wired card runs without the patch its driver asks for.
    m = Machine(s, "patch", installed=())
    d = m.pci("03:00.0", 0x10ec, 0x8168, 0x020000, "r8169")
    m.net(d, "eth0", carrier=1)
    m.log("r8169 0000:03:00.0: Direct firmware load for "
          "rtl_nic/rtl8168h-2.fw failed with error -2")
    verdict(m.one("ethernet"), "works", "a wired card without its patch",
            port="firmware-realtek", say="which is not installed")


def graphics(s):
    m = Machine(s, "gpu")
    d = m.pci("01:00.0", 0x10de, 0x1f95, 0x030000, "nouveau")
    m.put(d + "/drm/card1/dev", "")
    m.put(d + "/drm/card1/card1-HDMI-A-1/status", "")
    m.put(d + "/drm/renderD128/dev", "")
    verdict(m.one("graphics"), "works", "a render node")
    m.log("nouveau 0000:01:00.0: Direct firmware load for "
          "nvidia/tu102/gsp.bin failed with error -2")
    verdict(m.one("graphics"), "firmware", "a render node without its GSP",
            port="firmware-nvidia")
    m.drop("dev/kmsg")
    r = m.report()
    expect(r["kernel_log"] is False, "an absent log was read")
    verdict(r["devices"][0], "unchecked", "nouveau with the log unreadable",
            say="firmware-nvidia")
    # The medium's own part of that port holds every chip its driver can
    # start with it, so a render node there is as good as the whole port.
    m.put("var/lib/kpkg/db/firmware-nvidia-live", "1 1\n")
    verdict(m.one("graphics"), "works", "nouveau on the medium's part")
    m = Machine(s, "gpu-screen")
    d = m.pci("00:02.0", 0x1234, 0x1111, 0x030000, "bochs")
    m.put(d + "/drm/card0/dev", "")
    verdict(m.one("graphics"), "limited", "a card with no render node",
            level="note")
    # virtio-gpu makes its render node with and without a host that draws.
    m = Machine(s, "gpu-virtio")
    d = m.pci("00:02.0", 0x1af4, 0x1050, 0x030000, "virtio-pci")
    m.put(d + "/drm/card0/dev", "")
    m.put(d + "/drm/renderD128/dev", "")
    m.put(d + "/virtio0/features", "0100" + "0" * 60 + "\n")
    verdict(m.one("graphics"), "limited", "a virtual GPU with no 3D",
            level="note", say="processor does the drawing")
    m.put(d + "/virtio0/features", "1100" + "0" * 60 + "\n")
    verdict(m.one("graphics"), "works", "a virtual GPU the host draws for")
    m = Machine(s, "gpu-vmware")
    d = m.pci("00:0f.0", 0x15ad, 0x0405, 0x030000, "vmwgfx")
    m.put(d + "/drm/renderD128/dev", "")
    verdict(m.one("graphics"), "unchecked", "vmwgfx, which hides its 3D")


def sound(s):
    m = Machine(s, "sound")
    d = m.pci("00:1f.3", 0x8086, 0xa348, 0x040300, "snd_hda_intel")
    verdict(m.one("sound"), "fault", "a bound sound driver with no card")
    m.put(d + "/sound/card0/id", "PCH\n")
    verdict(m.one("sound"), "fault", "a card with no stream")
    m.put(d + "/sound/card0/pcmC0D0p/dev", "")
    verdict(m.one("sound"), "works", "a card that plays", say="to play.")
    m.put(d + "/sound/card0/pcmC0D0c/dev", "")
    verdict(m.one("sound"), "works", "a card that does both",
            say="play and record")
    # AMD's coprocessor beside the card that carries the sound, and a second
    # sound controller proper, which another card does not excuse.
    m.pci("07:00.5", 0x1022, 0x15e2, 0x048000)
    m.pci("07:00.6", 0x1022, 0x15e3, 0x040300)
    v = {x["id"]: x["verdict"] for x in m.report()["devices"]}
    expect(v == {"0000:00:1f.3": "works", "0000:07:00.5": "unchecked",
                 "0000:07:00.6": "no-driver"}, "three sound parts: %r" % v)


def usb(s):
    m = Machine(s, "usb")
    m.usb("usb1", 0x1d6b, 2, "xHCI Host Controller", [(9, 0, 0, "hub")], cls=9)
    d = m.usb("1-6", 0x04f2, 0xb6d0, "Integrated Camera",
              [(0x0e, 1, 0, "uvcvideo"), (0x0e, 2, 0, "uvcvideo"),
               (1, 1, 0, "snd_usb_audio")])
    rows = [(x["kind"], x["verdict"]) for x in m.report()["devices"]]
    expect(rows == [("sound", "fault"), ("camera", "fault")],
           "a camera with a microphone, nothing made: %r" % rows)
    m.put(d + "/1-6:1.0/video4linux/video0/dev", "")
    m.put(d + "/1-6:1.2/sound/card2/pcmC2D0c/dev", "")
    r = m.report()["devices"]
    rows = [(x["kind"], x["verdict"]) for x in r]
    expect(rows == [("sound", "works"), ("camera", "works")],
           "a camera with a microphone: %r" % rows)
    expect(r[1]["name"] == "Integrated Camera", "it is named %r" % r[1]["name"])

    # A security key and a light controller speak HID and make no input
    # device; a keyboard that makes none is at fault.
    m = Machine(s, "hid")
    m.usb("1-1", 0x1050, 0x0402, "FIDO key", [(3, 0, 0, "usbhid")])
    m.usb("1-2", 0x046d, 0xc31c, "Keyboard", [(3, 1, 1, "usbhid")])
    d = m.usb("1-3", 0x056a, 0x0357, "Tablet", [(3, 0, 0, "usbhid")])
    m.put(d + "/1-3:1.0/0003:056A:0357.0001/input/input4/name", "x\n")
    v = {x["id"]: x["verdict"] for x in m.report()["devices"]}
    expect(v == {"1-2": "fault", "1-3": "works"}, "HID devices: %r" % v)

    m = Machine(s, "midi")
    d = m.usb("1-1", 0x0582, 0x0001, "Piano", [(1, 3, 0, "snd_usb_audio")])
    m.put(d + "/1-1:1.0/sound/card3/midiC3D0/dev", "")
    verdict(m.one("sound"), "works", "a MIDI keyboard", say="MIDI")

    # A remote's receiver is driven from the kernel's media directory.
    m = Machine(s, "remote")
    m.usb("1-1", 0x0471, 0x0815, "eHome", [(0xff, 0, 0, "ite_cir")])
    expect(m.report()["devices"] == [], "a remote's receiver is a camera")

    # What a device calls itself reaches a terminal and a JSON reader.
    m = Machine(s, "hostile")
    m.usb("1-1", 0x0582, 0x0001, "Mic \x1b]0;x\x07\u009bé",
          [(1, 1, 0, None)])
    m.put("sys/class/power_supply/BAT0/type", "Battery\n")
    m.put("sys/class/power_supply/BAT0/capacity", "50\n")
    with open(os.path.join(m.root, "sys/class/power_supply/BAT0/model_name"),
              "wb") as f:
        f.write(b"DELL\xff\xc3\n")
    names = [x["name"] for x in m.report()["devices"]]
    expect(names == ["Mic ?]0;x??é", "DELL??"], "names are %r" % names)
    expect("\x1b" not in m.run().stdout, "an escape reached the terminal")

    m = Machine(s, "ipu")
    d = m.pci("00:05.0", 0x8086, 0x465d, 0x048000, "intel_ipu6")
    m.put(d + "/video4linux/video0/dev", "")
    verdict(m.one("camera"), "unchecked", "a camera on the processor's bus")

    m = Machine(s, "bt")
    d = m.usb("1-10", 0x0bda, 0x4852, "Bluetooth Radio",
              [(0xe0, 1, 1, "btusb"), (0xe0, 1, 1, "btusb")])
    hci = d + "/1-10:1.0/bluetooth/hci0"
    m.put(hci + "/uevent", "")
    verdict(m.one("bluetooth"), "unchecked", "a controller nobody asked")
    m.put("hci/hci0", "00:00:00:00:00:00\n")
    verdict(m.one("bluetooth"), "fault", "a controller with no address")
    m.log("bluetooth hci0: Direct firmware load for mrvl/pcie8897.bin "
          "failed with error -2")
    verdict(m.one("bluetooth"), "firmware", "the log naming hci0",
            port="firmware-misc")
    m.log()
    m.put("hci/hci0", "aa:bb:cc:dd:ee:ff\n")
    verdict(m.one("bluetooth"), "works", "a controller with an address")
    m.rfkill(hci + "/rfkill0", soft=1)
    verdict(m.one("bluetooth"), "off", "a controller switched off")

    m = Machine(s, "finger")
    m.usb("1-3", 0x04f3, 0x0c4b, "ELAN:Fingerprint", [(0xff, 0, 0, None)])
    verdict(m.one("fingerprint"), "unchecked", "a reader libfprint drives",
            say="elan")
    m = Machine(s, "finger-no")
    m.usb("1-3", 0x27c6, 0x538d, "Goodix", [(0xff, 0, 0, None)])
    verdict(m.one("fingerprint"), "no-driver", "a reader it does not")


def rest(s):
    m = Machine(s, "rest")
    m.pci("00:00.0", 0x8086, 0x4601, 0x060000)
    d = m.pci("06:00.0", 0x1e0f, 0x0001, 0x010802, "nvme")
    verdict(m.one("storage"), "unchecked", "a controller with no drive")
    m.put(d + "/nvme/nvme0/nvme0n1/size", "1\n")
    m.put(d + "/nvme/nvme0/nvme0n1/nvme0n1p1/size", "1\n")
    verdict(m.one("storage"), "works", "a drive and its partition",
            say="Its drive is nvme0n1")
    # A drive with several paths: the path is hidden, the drive is not.
    os.rename(os.path.join(m.root, d, "nvme/nvme0/nvme0n1"),
              os.path.join(m.root, d, "nvme/nvme0/nvme0c0n1"))
    verdict(m.one("storage"), "works", "a drive with paths",
            say="Its drive is nvme0n1")
    p = "sys/class/power_supply/"
    for k, v in (("BAT0/type", "Battery"), ("BAT0/present", "1"),
                 ("BAT0/capacity", "87"), ("BAT0/energy_full", "45000"),
                 ("BAT0/energy_full_design", "50000"), ("AC/type", "Mains"),
                 ("hidpp_battery_0/type", "Battery"),
                 ("hidpp_battery_0/scope", "Device")):
        m.put(p + k, v + "\n")
    verdict(m.one("battery"), "works", "a laptop's battery", say="90 %")
    m.drop(p + "BAT0/capacity")
    verdict(m.one("battery"), "fault", "a battery with no reading")
    t = "sys/bus/i2c/devices/i2c-ELAN0001:00"
    m.put(t + "/modalias", "acpi:ELAN0001:PNP0C50:\n")
    m.put("sys/bus/i2c/devices/0-0050/modalias", "i2c:spd\n")
    verdict(m.one("touch"), "no-driver", "a touchpad nothing drives",
            say="i2c_hid_acpi")
    m.bind(t, "i2c_hid_acpi")
    m.put(t + "/0018:04F3:0001.0001/input/input7/name", "x\n")
    verdict(m.one("touch"), "works", "a touchpad")
    # A failed load of a part not listed is still said, once.
    line = ("cs35l41-hda spi0-CSC3551:00-cs35l41-hda.%d: Direct firmware "
            "load for cirrus/cs35l41.bin failed with error -2")
    m.log(line % 0, line % 1)
    verdict(m.one("other"), "firmware", "a speaker amplifier",
            port="firmware-misc")
    m.log()
    kinds = [x["kind"] for x in m.report()["devices"]]
    expect("other" not in kinds, "a bridge is listed without --all")
    kinds = [x["kind"] for x in m.report("--all")["devices"]]
    expect(kinds.count("other") == 1, "--all does not list the bridge")

    r = m.run()
    expect(r.returncode == 0 and "[ ok ] Battery" not in r.stdout and
           "[warn] Battery: BAT0" in r.stdout and
           "[ ok ] Touchpad or touchscreen" in r.stdout,
           "the text report is %r" % r.stdout)
    expect(m.run("--bogus").returncode == 2, "an unknown option is taken")
    m = Machine(s, "nothing")
    r = m.run("--json")
    expect(r.returncode == 1 and not r.stdout and "no device" in r.stderr,
           "a machine with nothing to read: %r" % (r,))


TOOLS = os.path.abspath(sys.argv[1])
scratch = os.path.abspath(sys.argv[2])
for case in (wifi, wired, graphics, sound, usb, rest):
    case(scratch)
if fails:
    print("  hwcheck: %d failed" % fails)
    sys.exit(1)
print("  each verdict follows the state it names: up, down, switched off, "
      "silent, unbound, missing firmware")
