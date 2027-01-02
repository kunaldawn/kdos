## About
chezmoi keeps your dotfiles in one source directory, usually a Git repository, and applies them to
each machine. Templates cover what differs between machines, and secrets can be encrypted.

## Flags
- `-tags noupgrade` — leave out `chezmoi upgrade`, which would replace the packaged program with a
  download.
