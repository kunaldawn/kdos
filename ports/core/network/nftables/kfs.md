## About
nftables is the kernel's packet filter, and `nft` loads its rules. The KDOS [firewall]{.idx} is
written in it; see
[The firewall](../../../../docs/kdos/03-architecture/security-model.md#the-firewall).

## Flags
- `--with-json` — [netavark](#port-netavark), podman's network, runs `nft -j`. Without this every
  call fails.
- `--with-cli=readline` — Edit lines in `nft -i`. The default is editline.
- `--enable-extended-parser-errors` — Give better syntax errors. By default this follows which
  [bison](#port-bison) is found.
