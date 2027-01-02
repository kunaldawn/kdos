## Notes

`BROKEN_TESTS` names `cmd-interrupt`, which races a signal against a sleep and fails at random
under load; the install runs the unit tests first and stops on a failure.
