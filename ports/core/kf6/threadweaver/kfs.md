## About

ThreadWeaver is a library that keeps a queue of a program's jobs and spreads them over a pool of
threads, so the program can use several processor cores at once. A program describes its work as
jobs, collections and sequences, with dependencies between them. ThreadWeaver runs each one when
its turn comes, on the next free thread.

[okular](#port-okular), [kdevelop](#port-kdevelop) and [digikam](#port-digikam) use it. It needs
nothing beyond Qt Core, the non-graphical base module of the Qt toolkit.

## Notes

The source carries no translations, so the recipe has no `KF_SKIP_PO_PROCESSING`, the option other
KDE Frameworks recipes pass to leave translation files unbuilt.
