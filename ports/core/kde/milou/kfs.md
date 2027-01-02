## Notes

The build does not look for [kirigami](#port-kirigami), whose QML the results list imports. Keep it in
`depends`: a missing one shows only at run time, when the list does not load.
