## About

[mdds]{.idx} is a C++ library of multi-dimensional data structures: the flat segment tree, the
multi-type vector, the trie map and the R-tree. It is header-only: a program that uses it compiles
the code into itself, and there is no library file. [libixion](#port-libixion),
[liborcus](#port-liborcus) and [libetonyek](#port-libetonyek) are built against it; nothing links
it at run time.

## Notes

The recipe's `series = 3` line holds the port on mdds 3 (`mdds-3.0`). That is the API that the
held [libixion](#port-libixion) 0.20 and [liborcus](#port-liborcus) 0.20 require. mdds 4 installs
`mdds-4.0`, and only ixion 0.21 and orcus 0.22 accept it. See [libixion](#port-libixion) for why
the three are held.
