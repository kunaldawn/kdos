## Notes

Keep `-Dgnome_proxy=disabled`. It reads the `org.gnome.system.proxy` schema, which no port installs,
and GSettings aborts a program that asks for a missing schema.
