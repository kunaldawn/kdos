## About

These are the plugins of the KDE PIM programs: viewers for invitations, tickets, Markdown and source
code in KMail, editor tools, importers, and the calendar events in Plasma's clock.

## Flags

- `-D OPTION_ADD_AUTOGENERATETEXT=OFF` — no AI plugins, which send mail text to network services;
  libksieve, kmail and pim-sieve-editor leave them out too.
- `-D OPTION_ADD_MPCPROTOCOL=OFF` — no server that gives AI agents access to your mail and calendar.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KPim6PimCommonActivities=ON` — keep the plugins for Plasma
  activities; [pimcommon](#port-pimcommon) must have its activities library.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KPim6ImportWizard=ON`,
  `-D CMAKE_REQUIRE_FIND_PACKAGE_KPim6Itinerary=ON` — the importers and the ticket viewer, which are
  otherwise dropped silently.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Corrosion=ON` — the same for the ad blocker, which is in Rust.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Discount=ON` — otherwise Markdown is shown by Qt's simpler
  renderer.

## Notes

- Unpack the vendor bundle into `plugins/webengineurlinterceptor/adblock`. cargo runs there and
  finds the bundle's configuration by walking up; anywhere else, every crate is missing.
- It needs almost every other PIM library, so it is one of the last PIM ports that a build reaches.
