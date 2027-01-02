## Notes

libpcap is linked whenever it is found, with no switch, and gives `opusrtp --extract` its reader;
it is in `depends` so the feature does not follow build order.
