## About
[jellyfish]{.idx} is a Python library for approximate and phonetic string matching: finding
strings that are nearly the same, or that sound alike. It offers string distances and
similarities (Levenshtein, Damerau-Levenshtein, Hamming, Jaro, Jaro-Winkler, Jaccard) and
phonetic codes (Soundex, Metaphone, NYSIIS, Match Rating).

Its implementation is Rust, built by [maturin](#port-python3-maturin) from the vendor bundle into
`jellyfish/_rustyfish`. The bundle is an archive beside the recipe that holds the Rust packages
the build needs. [spyder](#port-spyder) depends on it.
