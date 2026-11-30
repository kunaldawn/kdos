## About

libspatialindex is a C++ library of spatial indexes, the R-tree among them, with a C interface,
`libspatialindex_c`, beside the C++ one. [qgis](#port-qgis) indexes features with it for
selection, snapping and nearest-neighbour search, and [spyder](#port-spyder) reaches it through
the Python `rtree` module.

## Notes

`nearest-neighbor-data-distance.patch` makes `nearestNeighborQuery` measure each leaf entry
through the data form of the comparator's `getMinimumDistance()`. Unpatched, 2.1 measures every
leaf entry through the bounding-box form, so the data form QGIS overrides, which measures a
feature's stored geometry, never runs: results are ranked by bounding box, and the maximum
distance is tested against the box's distance rather than the feature's.

QGIS refuses libspatialindex 2.1 or later at configure time because of
[libspatialindex issue 276](https://github.com/libspatialindex/libspatialindex/issues/276). The
qgis port's `10-libspatialindex_2_1.patch` removes that refusal, which is correct only because
this port carries the fix.
