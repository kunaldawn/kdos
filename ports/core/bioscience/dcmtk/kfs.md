## About
DCMTK is the OFFIS DICOM toolkit. DICOM is the file format and network protocol of medical
imaging, and DCMTK is the set of libraries and command-line tools that read, write and convert it.
The tools include:

- `dcmdump`, which prints a file's data set;
- `dcm2img`, which turns a DICOM image into PNM, BMP, PNG, TIFF, JPEG or JPEG-LS (the deprecated
  `dcm2pnm` and `dcmj2pnm` it supersedes are still installed);
- `img2dcm`, which wraps an ordinary image as DICOM;
- `dcm2json` and `dcm2xml`, which export the header;
- `storescu`, `storescp` and `findscu`, which send, receive and query images on a PACS (a picture
  archiving and communication system, the server that stores medical images) over the DICOM
  network protocol, with TLS from [openssl](#port-openssl).

The port installs the shared libraries and DCMTK's CMake package, so a program can be built
against it.

## Flags
- `-DDCMTK_ENABLE_LFS=lfs` — Use large-file support through the plain `off_t` interfaces. `off_t`
  is the C type that holds a position in a file. Left to detect the support itself, DCMTK's CMake
  code first tries the explicit `*64` interfaces with `-D_LARGEFILE64_SOURCE` and takes them when
  they compile. In [musl](../../../../docs/kdos/06-reference/glossary.md#musl), the C library KDOS
  uses, `off_t` is 64 bits already, and the headers declare `stat64`, `off64_t` and the rest only
  as aliases under `_LARGEFILE64_SOURCE`. The `*64` path therefore gains nothing and leans on names
  musl keeps for compatibility alone.
- `-DDCMTK_ENABLE_STL=ON` — Use the C++ standard library's containers, strings and algorithms
  instead of DCMTK's own replacements for them. On is upstream's default.
- `-DDCMTK_ENABLE_PRIVATE_TAGS=ON` — Build in the dictionary of vendors' private DICOM tags that
  DCMTK ships. Upstream's default is off.
- `-DDCMTK_ENABLE_MANPAGES=ON`, `-DDCMTK_WITH_DOXYGEN=OFF` — Install the manual page of every
  tool, and generate no API reference with Doxygen.
- `-DDCMTK_ENABLE_CHARSET_CONVERSION=oficonv`, `-DDCMTK_WITH_ICONV=OFF` — Convert between DICOM's
  character sets with oficonv. That is the module built into DCMTK from FreeBSD's Citrus iconv
  code, and DCMTK's `INSTALL` recommends it over a C library's iconv. The second flag tells the
  build not to look for libiconv or the C library's iconv at all.
- `-DDCMTK_WITH_OPENSSL=ON`, `-DDCMTK_WITH_OPENJPEG=ON`, `-DDCMTK_WITH_PNG=ON`,
  `-DDCMTK_WITH_TIFF=ON`, `-DDCMTK_WITH_XML=ON`, `-DDCMTK_WITH_ZLIB=ON` — Turn on the features
  that need another library: TLS and the signature module from [openssl](#port-openssl), JPEG 2000
  from [openjpeg](#port-openjpeg), PNG and TIFF output from [libpng](#port-libpng) and
  [libtiff](#port-libtiff), XML from [libxml2](#port-libxml2) and deflated transfer syntaxes from
  [zlib](#port-zlib).
- `-DDCMTK_WITH_THREADS=ON` — Build DCMTK's multi-threading support, with its code compiled
  reentrant, which means safe for several threads to run at once.
- `-DDCMTK_WITH_SNDFILE=OFF` — Build without libsndfile. This is upstream's default, written out.
  No source file includes `sndfile.h` or reads the `WITH_SNDFILE` define the switch sets. Turned
  on, it would only add `sndfile` to the `Requires.private` of DCMTK's pkg-config file.
- `-DDCMTK_WITH_WRAP=OFF` — Build the network servers without TCP wrappers access control. That
  feature needs libwrap, which is not in the tree.

## Notes
CVE-2026-5663 is a command injection through the `--exec-on-reception` and `--exec-on-eostudy`
options of `storescp`. It is fixed in 3.7.1, which sanitises every string it substitutes into
those commands.

Every `-DDCMTK_WITH_*=ON` above only asks for a feature. When the feature's library is missing,
DCMTK's CMake code prints a warning and builds without the feature. The `depends` line is what
makes each library present.
