## Notes

libguile needs the base flags' `-std=gnu11`: under C23 its empty-parameter `scm_t_subr` means
`(void)` and every subr call fails to compile.
