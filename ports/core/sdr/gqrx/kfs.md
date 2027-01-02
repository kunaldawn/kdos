## About
Gqrx is a software-defined radio receiver. It tunes and plays AM, FM and SSB, and shows a live
spectrum and waterfall. It is a Qt 6 program on [GNU Radio](#port-gnuradio), and reaches the radio
through [gr-osmosdr](#port-gr-osmosdr).

## Flags
- `-DFORCE_QT6=ON` — Stop if Qt 6 is missing. The default falls back to Qt 5.
- `-DCUSTOM_AIRSPY_KERNELS=OFF` — Let an Airspy radio keep its own filter. The default loads another
  one.
- `-DCCACHE=OFF` — Do not search for a compiler cache. The build environment already sets one.

## Notes
`build.sh` writes its own desktop entry over upstream's. Gqrx sets no desktop file name, so Qt names
the window `dk.gqrx.gqrx`, and `StartupWMClass` must say the same.
