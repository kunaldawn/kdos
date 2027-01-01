#!/bin/sh
# ██╗  ██╗██████╗  ██████╗ ███████╗
# ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
# █████╔╝ ██║  ██║██║   ██║███████╗
# ██╔═██╗ ██║  ██║██║   ██║╚════██║
# ██║  ██╗██████╔╝╚██████╔╝███████║
# ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
# ---------------------------------
#   testing/wifi-hwsim.sh — a booted KDOS joins WPA2, WPA3 and enterprise
#   Wi-Fi through its own NetworkManager
#
#   testing/vnc-shot.py --data-disk HOSTAPD.tar --root-script testing/wifi-hwsim.sh
#
# Runs in the guest, as root. mac80211_hwsim makes two radios that hear each
# other. One is moved into a network namespace, where hostapd and dnsmasq make
# it an access point NetworkManager cannot see; the other stays, and is what
# the desktop would connect with. HOSTAPD.tar is hostapd's package, uncompressed,
# which the medium does not carry; the script reads it off the first disk that
# holds a tar archive with usr/bin/hostapd or usr/sbin/hostapd in it.
#
# Each network passes when nmcli activates it, the station holds an address
# the access point leased and the access point answers a ping, and the wrong
# password passes when nmcli refuses it. Exits with the number that failed.
# ---------------------------------
set -u
W=/run/wifi-hwsim
rm -rf "$W"; mkdir -p "$W/pkg"
bad=0
say() { echo "wifi-hwsim: $*"; }
fail() { say "FAIL $*"; bad=$((bad + 1)); }

H=$(command -v hostapd || true)
if [ -z "$H" ]; then
	for d in /dev/vd? /dev/sd?; do
		[ -b "$d" ] || continue
		tar -xf "$d" -C "$W/pkg" 2>/dev/null
		H=$(find "$W/pkg" -type f -name hostapd -perm -100 2>/dev/null | head -n 1)
		[ -n "$H" ] && break
	done
fi
[ -n "$H" ] || { say "no hostapd on this system or on a data disk"; exit 99; }

modprobe mac80211_hwsim radios=2 || { say "no mac80211_hwsim"; exit 99; }
sleep 3
radio() { # the interface of the Nth simulated radio
	for i in /sys/class/net/*; do
		readlink -f "$i/device" 2>/dev/null | grep -q mac80211_hwsim && basename "$i"
	done | sort | sed -n "$1p"
}
STA=$(radio 1) AP=$(radio 2)
[ -n "$STA" ] && [ -n "$AP" ] || { say "two radios did not appear"; exit 99; }
PHY=$(basename "$(readlink -f "/sys/class/net/$AP/phy80211")")
nmcli device set "$AP" managed no
ip netns add ap
iw phy "$PHY" set netns name ap || { say "$PHY did not move into the namespace"; exit 99; }
inap() { ip netns exec ap "$@"; }
inap ip link set lo up
inap ip addr add 10.77.0.1/24 dev "$AP"
inap ip link set "$AP" up
inap dnsmasq --keep-in-foreground --conf-file=/dev/null --port=0 --interface="$AP" \
	--bind-interfaces --dhcp-range=10.77.0.50,10.77.0.99,5m \
	--dhcp-leasefile="$W/leases" --pid-file="$W/dnsmasq.pid" > "$W/dnsmasq.log" 2>&1 &

openssl req -x509 -newkey rsa:2048 -nodes -days 30 -subj /CN=ap.test \
	-addext subjectAltName=DNS:ap.test \
	-keyout "$W/key.pem" -out "$W/cert.pem" > /dev/null 2>&1
printf '* PEAP\n"kim" MSCHAPV2 "enterprise-pass" [2]\n' > "$W/eap_user"

ap() { # NAME LINES... — the access point, restarted as this network
	[ -s "$W/hostapd.pid" ] && kill "$(cat "$W/hostapd.pid")" 2>/dev/null && sleep 1
	n=$1; shift
	{
		printf 'interface=%s\ndriver=nl80211\nssid=%s\nhw_mode=g\nchannel=1\n' "$AP" "$n"
		printf '%s\n' "$@"
	} > "$W/hostapd.conf"
	inap "$H" -B -P "$W/hostapd.pid" -f "$W/hostapd-$n.log" "$W/hostapd.conf" > /dev/null ||
		{ fail "$n: hostapd did not start"; tail -n 5 "$W/hostapd-$n.log"; return 1; }
	i=0
	while [ $i -lt 20 ]; do
		nmcli device wifi rescan ifname "$STA" > /dev/null 2>&1
		sleep 2
		nmcli -t -f SSID device wifi list ifname "$STA" | grep -qx "$n" && return 0
		i=$((i + 1))
	done
	fail "$n: the network never appeared in a scan"
	return 1
}
joined() { # NAME — the connection holds a leased address and passes traffic
	a=$(ip -4 -o addr show dev "$STA" | sed -n 's/.*inet \(10\.77\.0\.[0-9]*\).*/\1/p')
	if [ -n "$a" ] && ping -c 2 -W 3 -I "$STA" 10.77.0.1 > /dev/null 2>&1; then
		say "ok   $1: $a, $(iw dev "$STA" link | sed -n 's/^[[:space:]]*SSID: //p')"
	else
		fail "$1: no address or no answer"
	fi
	nmcli connection delete "$1" > /dev/null 2>&1
}

if ap kdos-wpa2 wpa=2 wpa_key_mgmt=WPA-PSK rsn_pairwise=CCMP wpa_passphrase=correct-horse; then
	if nmcli -w 40 device wifi connect kdos-wpa2 password wrong-battery ifname "$STA" > /dev/null 2>&1; then
		fail "kdos-wpa2: a wrong password was accepted"
	else
		say "ok   kdos-wpa2 refuses a wrong password"
	fi
	nmcli connection delete kdos-wpa2 > /dev/null 2>&1
	nmcli -w 60 device wifi connect kdos-wpa2 password correct-horse ifname "$STA" 2>&1 | tail -n 1
	joined kdos-wpa2
fi
if ap kdos-wpa3 wpa=2 wpa_key_mgmt=SAE rsn_pairwise=CCMP ieee80211w=2 sae_password=correct-horse; then
	nmcli -w 60 device wifi connect kdos-wpa3 password correct-horse ifname "$STA" 2>&1 | tail -n 1
	joined kdos-wpa3
fi
if ap kdos-eap wpa=2 wpa_key_mgmt=WPA-EAP rsn_pairwise=CCMP ieee8021x=1 eap_server=1 \
	"eap_user_file=$W/eap_user" "ca_cert=$W/cert.pem" "server_cert=$W/cert.pem" \
	"private_key=$W/key.pem"; then
	nmcli connection add type wifi con-name kdos-eap ifname "$STA" ssid kdos-eap \
		wifi-sec.key-mgmt wpa-eap 802-1x.eap peap 802-1x.phase2-auth mschapv2 \
		802-1x.identity kim 802-1x.password enterprise-pass \
		802-1x.ca-cert "$W/cert.pem" 802-1x.domain-suffix-match ap.test > /dev/null
	nmcli -w 60 connection up kdos-eap 2>&1 | tail -n 1
	joined kdos-eap
fi

[ "$bad" -eq 0 ] || tail -n 8 "$W"/hostapd-*.log
kill "$(cat "$W/hostapd.pid")" "$(cat "$W/dnsmasq.pid")" 2>/dev/null
ip netns del ap
sleep 1
rmmod mac80211_hwsim
say "$bad failed"
exit "$bad"
