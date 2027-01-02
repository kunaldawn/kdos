## About
Reads spreadsheet files (ODF, Excel and Gnumeric) for [labplot](#port-labplot), and calculates them
with [libixion](#port-libixion).

## Notes
Keep `series = 0.20`. labplot 2.12 finds no newer orcus, and orcus 0.22 requires ixion 0.21 and
`mdds-4.0`; see [libixion](#port-libixion).
