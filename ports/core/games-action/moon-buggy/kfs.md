## About

Moon-buggy is an arcade game for the terminal: a buggy drives across the moon, and you jump its
craters and shoot meteors.

## Notes

Do not replace the install targets with `make install`. It also runs a hook that creates the score
file with the program just built, which ignores `DESTDIR` and writes to the build machine.

The package therefore ships `/var/lib/moon-buggy` empty, and the game keeps each user's scores in
`~/.mbscore`.
