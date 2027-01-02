## Notes

Only the game target is built: the `translations` target re-encodes every catalogue with GNU iconv's
`//TRANSLIT`, which musl's iconv does not implement.
