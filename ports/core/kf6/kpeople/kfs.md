## About

KPeople merges what several sources know about one person into one contact.
[kdeconnect](#port-kdeconnect) adds the phone's contacts, and
[plasma-phonebook](#port-plasma-phonebook) and [calindori](#port-calindori) are built on it.

## Flags

- `-D ENABLE_EXAMPLES=OFF` — Builds no examples.

## Notes

The package installs `KPeopleVCard.so`, which reads `~/.local/share/kpeoplevcard/`. Do not port the
separate kpeoplevcard project: it installs the same file.
