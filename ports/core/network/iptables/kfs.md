## Notes
`iptables`, `ip6tables` and their save and restore tools are linked to `xtables-nft-multi`, so they
write nftables rules and share the kernel's ruleset with `nft` and libvirt. Upstream's install
points them at the legacy binary.
