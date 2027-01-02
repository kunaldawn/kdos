## About
mandoc is the manual-page system of KDOS: `man`, `apropos`, `whatis` and `makewhatis`.

## Notes
`configure` takes no switches. It reads `configure.local`, ignores a name it does not know, and empties
`CFLAGS` and `LDFLAGS` first. What is not written in that file is lost.

Keep `UTF8_LOCALE`. The script asks `locale -a`, which is not installed yet, and would build mandoc with
no wide characters.

`script/phases/70_image/080_whatis.sh` indexes the two directories of `MANPATH_DEFAULT`. Add a new
directory there too, or `apropos` does not find its pages.
