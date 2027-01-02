## About

libspatialindex finds objects by where they are, through an R-tree. [qgis](#port-qgis) uses it to
select and snap map features, and [spyder](#port-spyder) through the Python `rtree` module.

## Notes

Keep the patch for as long as
[issue 276](https://github.com/libspatialindex/libspatialindex/issues/276) is open. Without it, a
nearest-neighbour search measures to a feature's bounding box and not to the feature, so QGIS gets
wrong results. QGIS refuses libspatialindex 2.1 or later for that reason. Its
`10-libspatialindex_2_1.patch` removes the refusal, which is right only while this port has the fix.
