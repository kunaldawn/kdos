## About

Hyperlink is a Python library for working with URLs, such as web addresses. It gives programs an
immutable URL type, one whose value cannot change once it is made. It parses, builds, joins and
normalises URLs, and it converts between the IRI form people read and the URI form sent on the
wire.

In KDOS, [python3-twisted](#port-python3-twisted)'s `twisted.python.url` is Hyperlink's `URL`
type.

## Notes

Internationalised host names go through [python3-idna](#port-python3-idna), which is in `depends`
for run time.
