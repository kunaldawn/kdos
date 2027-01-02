## About
Alkimia does exact arithmetic on money for [kmymoney](#port-kmymoney), and fetches prices of
currencies and shares.

## Flags
- `-D BUILD_WITH_WEBENGINE=ON` — For price sources that need JavaScript.
- `-D BUILD_APPLETS=OFF`, `-D BUILD_TOOLS=OFF` — No quote widgets and no `onlinequoteseditor`. KMyMoney has its own editor.
- `-D ENABLE_FINANCEQUOTE=OFF` — It needs Finance::Quote, which is not a port.
- `-D CMAKE_DISABLE_FIND_PACKAGE_MPIR=ON` — CMake would take MPIR before [gmp](#port-gmp).
