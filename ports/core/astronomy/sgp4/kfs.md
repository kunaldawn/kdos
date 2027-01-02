## Notes

The project declares GoogleTest through FetchContent even with the tests off; the recipe carries it
as a source and points `FETCHCONTENT_SOURCE_DIR_GOOGLETEST` at it.
