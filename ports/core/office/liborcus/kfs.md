## About

[liborcus]{.idx} is a library that reads spreadsheet files. Its importers cover ODF spreadsheets,
Excel's XLSX and XML formats and Gnumeric files. It reads each into a document model whose
formulas [libixion](#port-libixion) calculates.

In KDOS, [labplot](#port-labplot) imports spreadsheets through it. The package also installs the
`orcus-*` conversion tools and a Python module.

## Notes

`series = 0.20` holds the port on orcus 0.20, so an update stays on that line of releases. It is
the API that [labplot](#port-labplot) 2.12 finds (`liborcus-0.20` and older). orcus 0.22 requires
ixion 0.21 and `mdds-4.0`; see [libixion](#port-libixion) for why the three are held.
