## About

KUnitConversion converts between units. KRunner and the unit converter widget answer "10 km in
miles" with it, and [kalzium](#port-kalzium) uses it.

## Notes

Currencies need the network: the library downloads the European Central Bank's daily rates when a
program asks for one. Without a saved copy they give no result.

`KF_SKIP_PO_PROCESSING` means that units are known by their English names only.
