## About

This library finds Windows machines, Samba servers, printers and cameras on the local network by
WS-Discovery. The smb worker of kio-extras lists the hosts under `smb:/` with it.

## Notes

A probe goes to the multicast address 239.255.255.250, port 3702, and each host answers from its own
address. Discovery lists nothing when the firewall drops those answers.
