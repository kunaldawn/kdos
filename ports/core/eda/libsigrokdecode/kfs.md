## Notes

The library links `pkg-config --libs python3-embed`: configure's probe falls through to plain
`python3`, which carries no `-lpython`, and every consumer then fails to link on Python symbols.
