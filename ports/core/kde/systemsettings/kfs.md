## About

System Settings is the window that shows every settings page. The pages come from the packages that own
each subject, and the package adds a KRunner plugin that finds a page by name.

## Notes

Both patches are for the screen reader and the keyboard, and each has a counterpart to move with it.
[kcmutils](#port-kcmutils) has the same change as `page-stack-accessible.patch` for the dialog of
`kcmshell6`. `sidebar-list-focus.patch` names and frames the lists, but what Orca says on entering one
comes from `quickwidget-focus-accessible.patch` in [qt6-qtdeclarative](#port-qt6-qtdeclarative).
