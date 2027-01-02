## Notes

osdGPU opens `libGL.so.1` at run time and asks it for `glXGetProcAddressARB`, so the GPU path needs
the GLX-enabled libglvnd.
