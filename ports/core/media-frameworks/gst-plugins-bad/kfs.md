## About

This is the "bad" plugin set of GStreamer, the media framework programs use to play, record and
convert audio and video. The name is upstream's: it holds the plugins upstream considers less
mature or less reviewed. It also holds libraries other GStreamer components build on, among them
`gstreamer-play`, the VA-API, Vulkan and Wayland video libraries, WebRTC (`webrtcbin`), and the
HLS and DASH elements.

[gtk4](#port-gtk4) plays video through its `gstreamer-play` library, and the WebKitGTK ports, Qt 5
and Qt 6 Multimedia, wxWidgets, Dino, Kamoso, AudioTube and Strawberry depend on it.

## Flags

Meson, the build system, can leave an optional plugin at `auto`, which builds it only when its
library is found. Here every plugin that links an outside library is named instead, `enabled` or
`disabled`. An `enabled` library that goes missing fails the configure instead of giving a thinner
package, and a `disabled` one stays off whatever else is installed first.

The vendor GPU plugins `nvcodec`, `qsv` and `hip` are the exception: they stay at `auto` and are
built. They link no library beyond GLib and GStreamer's own, and load NVIDIA's, Intel's or AMD's
runtime only when they run. Intel's runtime is [vpl-gpu-rt](#port-vpl-gpu-rt), which drives the
GPU through [intel-media-driver](#port-intel-media-driver). `qsv` compiles Intel's dispatcher from
the copy in the source and reaches the GPU through the VA library built here.

- `-Dintrospection=enabled` — Generates the GIR files for the libraries, such as `GstPlay-1.0`
  and `GstWebRTC-1.0`. A GIR file describes a library's functions so that other languages can call
  them. These include the `Gst-1.0` and `GstBase` GIRs, so [gstreamer](#port-gstreamer) and
  [gst-plugins-base](#port-gst-plugins-base) are built with introspection too.
- `-Dx11=disabled`, `-Dgtk3=disabled` — Builds no X11 support in the RFB (VNC) source, and no
  `gtkwaylandsink`, the GTK 3 Wayland video sink. The Vulkan library's X11 window system is
  governed by `-Dvulkan-windowing` instead. [gst-plugins-good](#port-gst-plugins-good)
  builds the GTK 3 `gtksink`.
- `-Dorc=enabled`, `-Dorc-compiler=disabled` — Uses [orc](#port-orc) for the SIMD kernels, the
  inner loops that work on several values at once, from the pre-generated C files in the source.
- `-Dgpl=enabled` — Allows the plugins whose libraries are GPL. Upstream's default is off, and
  with it off, `x265`, `faad` or `resindvd` named `enabled` stops the configure.
- `-Dx265=enabled` — Builds HEVC encoding through [x265](#port-x265).
- `-Dfaad=enabled` — Builds AAC decoding through [faad2](#port-faad2).
- `-Dsvtav1=enabled` — Builds AV1 encoding through [svt-av1](#port-svt-av1).
- `-Dfdkaac=enabled` — Builds AAC encoding through [fdk-aac](#port-fdk-aac).
- `-Dopenjpeg=enabled` — Builds JPEG 2000 through [openjpeg](#port-openjpeg).
- `-Dassrender=enabled` — Draws SSA/ASS subtitles over video, through [libass](#port-libass).
- `-Dopus=enabled`, `-Dwebp=enabled`, `-Drsvg=enabled`, `-Dsndfile=enabled`,
  `-Dopenexr=enabled`, `-Dbz2=enabled` — Builds Opus parsing, WebP, SVG decoding and overlays, the
  formats [libsndfile](#port-libsndfile) reads (`sfdec`; upstream builds no encoder), OpenEXR
  decoding, and bzip2.
- `-Dzbar=enabled` — Builds the `zbar` element, which reads barcodes and QR codes from video
  through [zbar](#port-zbar).
- `-Dfluidsynth=enabled` — Builds MIDI synthesis through [fluidsynth](#port-fluidsynth).
- `-Dcolormanagement=enabled` — Builds colour-management correction through
  [lcms2](#port-lcms2).
- `-Danalyticsoverlay=enabled` — Draws the results of video-analytics elements over the video,
  with Cairo and Pango.
- `-Dwebrtcdsp=enabled` — Builds echo cancellation and noise suppression, through
  [webrtc-audio-processing](#port-webrtc-audio-processing).
- `-Dwebrtc=enabled`, `-Dsrtp=enabled`, `-Ddtls=enabled`, `-Dsctp=enabled` — Builds `webrtcbin`,
  for peer-to-peer calls, and the parts it needs: ICE through [libnice](#port-libnice), media as
  SRTP through [libsrtp](#port-libsrtp), keys negotiated over DTLS with
  [openssl](#port-openssl), and data channels over SCTP.
- `-Dsctp-internal-usrsctp=enabled` — Builds the SCTP plugin on the copy of usrsctp in the source.
  This is upstream's default, and usrsctp is not a port.
- `-Dresindvd=enabled` — Builds `rsndvdbin`, DVD playback with menus, through
  [libdvdnav](#port-libdvdnav) and [libdvdread](#port-libdvdread).
- `-Dchromaprint=enabled` — Builds audio fingerprints through [chromaprint](#port-chromaprint),
  for taggers that look a track up.
- `-Dopenmpt=enabled` — Plays tracker modules (MOD, XM, IT, S3M) through
  [libopenmpt](#port-libopenmpt).
- `-Dva=enabled`, `-Dudev=enabled`, `-Ddrm=enabled` — Builds the VA-API hardware decoders and
  encoders, which hand the work to the GPU, through [libva](#port-libva).
  [libdrm](#port-libdrm) and [libgudev](#port-libgudev) find and open the GPU.
- `-Dkms=enabled`, `-Dwayland=enabled`, `-Dgl=enabled` — Builds the KMS and Wayland video sinks
  and the OpenGL integration.
- `-Dvulkan=enabled`, `-Dvulkan-video=enabled`, `-Dvulkan-windowing=wayland` — Builds the Vulkan
  elements and Vulkan Video decoding and encoding, with Wayland as their only window system. The
  shaders are compiled at build time with `glslc` from [shaderc](#port-shaderc) when it is
  installed, and otherwise with [glslang](#port-glslang), the one in `depends`.
- `-Ddash=enabled`, `-Dhls=enabled`, `-Dsmoothstreaming=enabled`, `-Dttml=enabled` — Builds the
  older adaptive-streaming demuxers and the TTML subtitle parser and renderer.
- `-Dhls-crypto=openssl` — Decrypts AES-encrypted HLS segments with [openssl](#port-openssl).
- `-Dcurl=enabled`, `-Dcurl-ssh2=enabled` — Builds the curl network source and sink, with SFTP and
  SCP through [libssh2](#port-libssh2).
- `-Daes=enabled` — Builds the AES encryption and decryption elements.
- `-Dsrt=enabled` — Builds SRT (Secure Reliable Transport) streaming, through
  [libsrt](#port-libsrt).
- `-Daom=disabled` — Builds no AV1 elements through libaom, which is not a port. svt-av1 is the
  tree's AV1 encoder.
- `-Dbluez=disabled`, `-Dsbc=disabled`, `-Dldac=disabled`, `-Dopenaptx=disabled`,
  `-Dlc3=disabled` — Builds no Bluetooth audio elements or Bluetooth codecs. Bluetooth audio is
  [pipewire](#port-pipewire)'s, built with its bluez5 codecs.
- `-Dlibde265=disabled` — Builds no HEVC decoder through libde265.
  [gst-libav](#port-gst-libav) decodes HEVC.
- `-Dcodec2json=disabled`, `-Dqroverlay=disabled`, `-Dv4l2codecs=disabled`,
  `-Duvch264=disabled`, `-Duvcgadget=disabled` — Builds no codec-to-JSON debugging element, no
  QR-code overlay, no Video4Linux stateless decoders, no UVC H.264 camera source and no UVC gadget
  sink.
- `-Davtp=disabled` through `-Daja=disabled` — Pins off each of the remaining plugins that link an
  outside library: AVTP, bs2b, dc1394, DirectFB, DTS, FAAC, Flite, GME, Ghostscript, GSM,
  IQA, iSAC, LADSPA, LCEVC, LV2, microdns, modplug, mpeg2enc, MPEG-H, mplex, Intel Media SDK,
  Musepack, neon, nvCOMP, the NVIDIA DeepStream wrapper, ONNX, OpenAL, OpenCV, OpenH264, OpenNI2,
  RTMP, SoundTouch, spandsp, the SVT HEVC and JPEG XS encoders, teletext, TensorFlow Lite,
  tinyalsa, VMAF, the VisualOn encoders, WildMIDI, WPE, ZXing and AJA.
