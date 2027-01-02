## Notes

The build walks the bundle record by record and fails unless the last record ends on its last byte.
The kernel loads nothing from a bundle with one stray file in it, and says nothing.
