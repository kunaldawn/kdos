## Notes
Keep [glu](#port-glu) in `depends`. Without it, or without OpenGL, upstream leaves out the 3-D Roxdoku
puzzles. `-D CMAKE_REQUIRE_FIND_PACKAGE_OpenGL=ON` guards only OpenGL.
