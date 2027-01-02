## Notes

The source file is `git archive --prefix=ptouch-print-$version/ $_commit | gzip -n -9` of the
`v$version` tag and exists only in the source archive; upstream's cgit serves no snapshots. git
must be on the path or cmake refuses to configure.
