## Notes
The FlatBuffers release beside the source fills the empty submodule; flatc is built from it, and its
headers are installed with the generated ones. musl has no `strtoll_l`, so
`FLATBUFFERS_LOCALE_INDEPENDENT=0` is defined here and in every consumer that includes those
headers, `sdrangel` among them.
