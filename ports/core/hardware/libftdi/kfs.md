## Notes

Upstream installs `libftdipp1.pc` even without the C++ library, so `build.sh` deletes it. A
configure that finds it links `-lftdipp1` and fails.
