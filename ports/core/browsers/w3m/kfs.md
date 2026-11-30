## About

w3m is a text-mode web browser and pager. It runs in a terminal or on a bare console, lays HTML
tables out on the character grid, and opens a link in a graphical browser through `xdg-open`
when asked to. KDOS also uses it as a renderer: `w3m -dump` turns an HTML mail into readable text
(see [Rendering attachments](../../../../docs/kdos/02-user-guide/administration.md#rendering-attachments)).

## Notes

The desktop entry is KDOS's own. Its `Exec=` passes `-v`, w3m's visual start: started from Start
with no address, w3m opens its welcome page instead of printing its usage and exiting, which would
close the terminal before anything is seen. An address given to the entry is opened as usual.
