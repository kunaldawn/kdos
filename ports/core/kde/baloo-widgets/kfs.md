## About

baloo-widgets is a set of interface parts that show and edit information about a file: the file
metadata panel, the tag and rating editors and the file-information dialog. The file manager
[dolphin](#port-dolphin) shows them. They read what the file indexer [baloo](#port-baloo) has
indexed and what [kfilemetadata](#port-kfilemetadata) extracts from a file.

The port also installs the `baloo_filemetadata_temp_extractor` helper, a small program those
widgets run for a file the index does not cover.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the interface translations in `po/`. The image
  is English only, so they would not be shipped (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
