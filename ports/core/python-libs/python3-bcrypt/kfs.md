## About
[bcrypt]{.idx} is the bcrypt password hash for Python, written in Rust. [spyder](#port-spyder) depends
on it.

## Notes
The crate is in `src/_bcrypt`, as `vendordir` says, but unpack the bundle at the top of the source. pip
runs cargo there, and cargo looks for its configuration upwards from that directory.
