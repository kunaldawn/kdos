## Notes

The model importer is Qt's bundled Assimp: Qt 3D asks for Assimp 5, and the assimp port's 6.x
declares `SameMajorVersion`, so a system build finds nothing and drops the feature.
