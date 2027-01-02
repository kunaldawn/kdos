## About

AdwaitaLegacy holds the full-colour icons that GNOME moved out of Adwaita.
[adwaita-icon-theme](#port-adwaita-icon-theme) inherits from it, so a program that asks for an old
name such as `document-open` still gets a picture.

## Notes

Keep [gtk3](#port-gtk3) in `depends`: the configure stops without `gtk-update-icon-cache`.

Upstream puts its licences in adwaita-icon-theme's directory. `build.sh` moves them, because two
packages cannot own one path.
