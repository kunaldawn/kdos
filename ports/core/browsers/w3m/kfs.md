## About

w3m is a web browser that works in text mode, and a pager, a program for reading long text a
screen at a time. It runs in a terminal or on a bare console and lays HTML tables out on the
character grid. When you ask it to, it opens a link in a graphical browser through `xdg-open`.

KDOS also uses it as a renderer: `w3m -dump` turns an HTML mail into readable text (see
[Rendering attachments](../../../../docs/kdos/02-user-guide/administration.md#rendering-attachments)).

## Notes

The desktop entry, the file that puts w3m in the application menu, is KDOS's own. Its `Exec=`
line passes `-v`, w3m's visual start. Started from Start with no address, w3m then opens its
welcome page. Without `-v` it would print its usage and exit, which would close the terminal
before anything is seen. An address given to the entry is opened as usual.
