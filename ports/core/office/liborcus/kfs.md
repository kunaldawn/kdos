## About

[liborcus]{.idx} is a library of spreadsheet document importers: ODF spreadsheets, Excel's XLSX
and XML formats and Gnumeric files, read into a document model whose formulas
[libixion](#port-libixion) calculates. [labplot](#port-labplot) imports spreadsheets through it.
The package also installs the `orcus-*` conversion tools and a Python module.

## Notes

`series = 0.20` holds the port on orcus 0.20, the API that [labplot](#port-labplot) 2.12 finds
(`liborcus-0.20` and older). orcus 0.22 requires ixion 0.21 and `mdds-4.0`; see
[libixion](#port-libixion) for why the three are held.
