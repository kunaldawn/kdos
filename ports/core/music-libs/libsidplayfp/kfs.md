## Notes

Keep `libresidfp` in `depends`. It has no configure switch and is found through pkg-config. Without
it only the SIDLite engine is built, and audacious-plugins drops its SID plugin.
