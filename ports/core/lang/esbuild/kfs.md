## About
[esbuild]{.idx} joins JavaScript and TypeScript files into one and shortens them. KDOS has it for
[chromium](#port-chromium), whose build uses `/usr/bin/esbuild` in place of the program in its source.

## Notes
Bump it only with chromium. `series` holds the release that the `DEPS` file of Chromium's DevTools front
end names. When a new Chromium names another, move `version` and `series` together.
