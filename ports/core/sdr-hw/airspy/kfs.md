## Notes
`airspy.c` declares its own `typedef int bool`, which C23 rejects. Compile it as an older C:
`-std=gnu17` here, which comes after the tree's `-std=gnu11` and wins.
