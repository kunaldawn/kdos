## About
The standard Unix password manager: a shell script that keeps each password in a file encrypted with
[gnupg](#port-gnupg), in a directory that can be a git repository.

## Notes
`klipper-sensitive.patch` calls `qdbus6`, because there is no `qdbus` here. The script hides the call's
errors, so under the wrong name a copied password stays in the clipboard history and nothing says so.
