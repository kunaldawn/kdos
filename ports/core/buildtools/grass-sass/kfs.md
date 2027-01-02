## About
grass compiles Sass style sheets to CSS. [Fractal](#port-fractal) needs it: its style sheets use
`@use`, which [sassc](#port-sassc) does not have.

## Flags
- `-p grass` — Build the command-line program of the workspace, which pulls in the others.

## Notes
The port must not be called `grass`. That is the geographic information system's name, and the
catalogue check refuses a box app with a port's name.
