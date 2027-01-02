## About
The scanner generator that builds many ports, mostly those that need [bison](#port-bison) too.

## Notes
- `build.sh` links `lex` to `flex`, which upstream's install does not. `make` calls `lex` by default.
- flex runs `/usr/bin/m4` each time, so [m4](#port-m4) is needed at run time too.
