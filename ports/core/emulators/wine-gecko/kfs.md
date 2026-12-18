## About

Wine Gecko is the HTML engine that Wine's MSHTML loads. MSHTML is the Windows component that
programs use to show web pages. Wine Gecko is a build of Gecko for Windows. The port installs the
32- and 64-bit trees that upstream publishes into `/usr/share/wine/gecko`. Wine finds them there,
so it does not download them on a prefix's first start. A prefix is the directory in which Wine
keeps one Windows installation.

## Notes

- **The licence text is inside `omni.ja`.** The trees carry no licence file of their own. The
  MPL 2.0 and every third-party notice are in `chrome/toolkit/content/global/license.html` inside
  that jar, an archive in ZIP format, and [unzip](#port-unzip) extracts the page into
  `/usr/share/licenses/wine-gecko`. Gecko's jar puts its index ahead of the entries, so `unzip`
  warns and exits 2 although it extracts the file whole. `build.sh` accepts 2, and fails unless
  the extracted page names the Mozilla Public License.
