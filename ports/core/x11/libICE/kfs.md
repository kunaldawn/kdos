## Notes

Musl has no `arc4random_buf`, so configure links `libbsd-overlay` whenever libbsd is installed;
libbsd stays in `depends` so the link does not follow build order.
