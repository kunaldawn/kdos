## About

pyenchant lets Python programs check spelling. It calls the [enchant](#port-enchant) library, which
picks a dictionary engine such as [hunspell](#port-hunspell) and finds the installed dictionaries.
[novelWriter](#port-novelwriter) uses it.

## Notes

It opens `libenchant-2` through ctypes, so no link records the dependency.
