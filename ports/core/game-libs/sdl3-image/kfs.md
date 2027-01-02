## Notes

Name every codec switch and keep `DEPS_SHARED=OFF`. Upstream's defaults pick a bundled decoder or
open the library at run time, and a missing library is then a format that stops working in silence.
