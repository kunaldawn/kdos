## Notes
A machine that hosts a network game listens on TCP 7442, which
[the firewall](../../../../docs/kdos/03-architecture/security-model.md#the-firewall) blocks. Joining a
game needs no rule.

The game runs `kwin4/kfourinlineproc` from its working directory before it looks on `PATH`, so do not
start it in a directory that other people can write.
