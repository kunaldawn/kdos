## About
Wine Gecko is the engine with which Wine shows web pages inside Windows programs. Upstream's 32-bit
and 64-bit trees go to `/usr/share/wine/gecko`, so Wine does not download them.

## Notes
The version must be the `GECKO_VERSION` in [wine](#port-wine)'s `appwiz.cpl`. Wine accepts no other.

The licence is inside `omni.ja`. `unzip` extracts it whole but exits 2, because of where that
archive keeps its index. `build.sh` accepts 2 and then checks the text.
