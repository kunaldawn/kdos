## About

The Noto Sans faces for Arabic, Hebrew, Armenian, Georgian, the Indic scripts, Sinhala, Thai, Lao,
Khmer, Myanmar and Ethiopic. Without them those scripts show as empty boxes.

## Notes

- `version` is a number for the whole port. Each script has its own release, in a helper such as
  `_arab`; bump those by hand. `ports/update` reads the Arabic repository, whose newest tag can belong
  to another face.
- Noto Sans Oriya has only Regular and Bold.
- `56-noto-scripts.conf` must sort before the `57-dejavu-*.conf` files, which claim some of these
  scripts. Gurmukhi and Sinhala are left out of its lists, because their symbols and Latin letters
  would replace the default face's.
