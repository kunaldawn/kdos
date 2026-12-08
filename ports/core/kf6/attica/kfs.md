## About

Attica is the KDE Frameworks library that lets a program browse the KDE Store (`store.kde.org`)
and download from it. It is a client for the Open Collaboration Services API, the REST interface
the store speaks; a REST interface is a set of web addresses a program queries over HTTP. Attica
lists providers, categories and content, and fetches download links for them.

In KDOS, [knewstuff](#port-knewstuff) is built on it, and the "Get New…" dialogs of KDE programs
reach the store through the two together. Attica needs nothing beyond Qt Core and Qt Network.
