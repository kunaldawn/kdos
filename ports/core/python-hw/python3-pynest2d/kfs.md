## Notes

sip's own backend builds the module in place of upstream's Conan and CMake build. `-std=c++17` in
`extra-compile-args` must stay: sip compiles as C++11, and the headers need C++17.
