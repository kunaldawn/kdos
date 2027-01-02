## About
chess-tui is chess in a terminal, against a person, a chess engine or Lichess. The desktop entry starts
it with [stockfish](#port-stockfish), because it has no engine by default and a game against the
computer stops without one.

## Notes
AWS-LC is compiled in through the `aws-lc-sys` crate. When a bump moves that crate, change its row in
`src/system/kdos-tools/secdb/bundled.txt` too; see
[Bundled copies](../../../../docs/kdos/03-architecture/packaging.md#bundled-copies).
