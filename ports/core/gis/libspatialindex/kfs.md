## About

libspatialindex is a C++ library of spatial indexes, the R-tree among them. A spatial index is a
data structure that finds objects by where they are, for example everything inside a rectangle or
the object nearest a point, without checking every object in turn. The library has a C interface,
`libspatialindex_c`, beside the C++ one.

Two ports use it. [qgis](#port-qgis) indexes map features with it for selection, snapping and
nearest-neighbour search, and [spyder](#port-spyder) reaches it through the Python `rtree`
module.

## Notes

The port carries one patch, `nearest-neighbor-data-distance.patch`. A nearest-neighbour search
can take a comparator whose `getMinimumDistance()` comes in two forms: one measures to an entry's
bounding box, the rectangle that encloses it, and the other measures to the entry's data.

Unpatched, 2.1 measures every leaf entry through the bounding-box form. The data form, which QGIS
overrides to measure a feature's stored geometry, then never runs. Results are ranked by bounding
box, and the maximum distance is tested against the box's distance rather than the feature's. The
patch makes `nearestNeighborQuery` measure each leaf entry through the data form.

QGIS refuses libspatialindex 2.1 or later at configure time because of
[libspatialindex issue 276](https://github.com/libspatialindex/libspatialindex/issues/276). The
qgis port's `10-libspatialindex_2_1.patch` removes that refusal, which is correct only because
this port carries the fix.
