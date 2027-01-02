## Notes

It is built standalone against the installed llvm and clang packages. `LLVM_TARGETS_TO_BUILD` stays
unset, because it arrives from `LLVMConfig` and decides the ABI and disassembler plugins.
`LLDB_INCLUDE_TESTS` must be set, or the test suite builds. `LLVM_MAIN_SRC_DIR` must name this tree
for the man-page build to find `llvm_sphinx`.
