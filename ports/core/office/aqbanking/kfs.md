## About
AqBanking talks to banks: balances, transactions, transfers and the files banks exchange.
[gnucash](#port-gnucash) and [kmymoney](#port-kmymoney) use it, and `aqbanking-cli` does the same from
a shell.

## Flags
- `--with-backends="aqhbci aqofxconnect aqnone"` — FinTS for German banks, OFX Direct Connect, and accounts with no online access. EBICS needs xmlsec, which is not a port.
- `--with-build-datetime="@$SOURCE_DATE_EPOCH"` — Two builds then give the same files.

## Notes
`aqebics-tool` and `aqpaypal-tool` are installed all the same, and cannot work.
