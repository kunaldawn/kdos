## Notes

The configure runs Perl and Python generators whose modules (Path::Tiny, Moo and its dependencies,
the Template Toolkit, pysol_cards) are build-only sources unpacked beside the tree and never
installed. The Python deal generators import pysol_cards at run time, so they are removed.
