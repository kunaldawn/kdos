## About
Smallstep's tool for private certificates. It sets up [step-ca](#port-step-ca), asks it for certificates,
and inspects keys and JWTs.

## Notes
The command is `step-cli`, because `/usr/bin/step` belongs to KDE's physics simulator,
[step](#port-step), and kpkg refuses a path with two owners. Its own help still says `step`.
