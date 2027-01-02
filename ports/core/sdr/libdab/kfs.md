## Notes
`LIB_INSTALL_DIR` must be set: the install rule reads it and never sets it, and would put the
library in `/usr`. `X64_DEFINED` (the SSE2 Viterbi decoder) is passed on x86-64 only, because the
NEON switch forces 32-bit Arm code.
