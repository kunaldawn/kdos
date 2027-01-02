## Notes

`ac_cv_search_trunc=` is required on musl. Without it configure writes `none required` into
`libfyaml.pc`'s `Libs`, and every consumer links two libraries named `none` and `required`.
