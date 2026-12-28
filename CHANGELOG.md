# Changelog

All notable changes to this project are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

This is the independently maintained fork at
[github.com/MikoWhy91/qnapi](https://github.com/MikoWhy91/qnapi).
Upstream QNapi last released **0.2.3** in May 2017; this skip of 0.2.4 avoids
clashing with upstream's moving `0.2.4-snapshot` builds.

## [Unreleased]

### Changed

- Building needs Qt 6.4 or newer, CMake 3.21 and a C++20 compiler. Qt 5 and the
  Qt5Compat module are no longer used.
- Text encodings come from Qt 6 itself. ISO-8859-16 is no longer available. The
  macOS app reads and writes only Unicode and ISO-8859-1, and leaves the encoding
  of other subtitles (e.g. windows-1250) unchanged.
- The list of all encodings in the options shows only their usual names.
- Opening files in an already running QNapi uses one implementation on all
  systems. File paths can be longer than 2 KB on Windows.

### Fixed

- Files opened while QNapi waits in the notification area are downloaded also
  when nothing has been downloaded since it started.
- "Create an account" in the Napisy24 menu opens the registration page.

## [0.3.1] - 2026-12-28

First release published at
[github.com/eagleeyetom/qnapi](https://github.com/eagleeyetom/qnapi), based on
version 0.3.0 of the MikoWhy91 fork. Version 0.3.0 was not published there.

### Added

- Downloaded subtitles get a language code in the file name (e.g.
  `movie.en.srt`), so that media players recognize their language. It can be
  turned off in the General options tab (`qnapi/language_tag`). Directory scan
  recognizes such files in the preferred language.

### Changed

- The Windows and macOS packages use Qt 6.12, which needs macOS 14.4 or newer.
  The Linux packages are built on Ubuntu 24.04, as GitHub is retiring 22.04.

### Fixed

- Encoding detection no longer takes slightly damaged UTF-8 subtitles for another
  encoding, which corrupted their characters.
- Subtitles in the SRT format are saved as `.srt` also when the service delivers
  them as `.txt`, unless another extension is chosen in the options.
- The options window showed the default target format, SRT, as no conversion, and
  saving the options turned the conversion off.
- Subtitles list, converter, options and About window are readable with a dark
  system theme. Matching and not matching subtitles are marked with a colored
  bar and a light tint, and long names are shortened to fit the list.
- Memory corruption at every start on Windows: the code creating the
  single-instance channel used the class layout of the Linux/macOS version. The
  program often crashed on exit, e.g. with `--version`.
- The macOS app is signed again (ad hoc) after the Qt libraries are copied into
  it, as Apple silicon Macs refuse programs without a valid signature.

## [0.3.0] - 2026-10-08

First release of the maintained fork. A free
[OpenSubtitles.com](https://www.opensubtitles.com) API key is required for that
engine (create a consumer named **QNapi** under Profile → API consumers).

### Added

- OpenSubtitles.com REST API engine (replaces the disabled opensubtitles.org
  XML-RPC API): API key field, optional login for a higher download quota,
  two-letter language codes, and explicit handling of invalid keys, HTTP errors,
  rate limits and exhausted quota (including the server's reset time).
- Qt Test suite run through CTest (hashes, subtitle conversion, encoding,
  config, CLI arguments, 7-Zip, search/selection with fake engines, and
  OpenSubtitles against a local mock HTTP server). Tests never call live
  subtitle services.
- GitHub Actions CI for Linux (Ubuntu 22.04 / Qt 6 and Ubuntu 24.04 / Qt 5.15),
  macOS 14 / Qt 6.8, and Windows 2022 / Qt 6.8 (MSVC), including package
  artifacts.
- CMake cache variable `QNAPI_DISPLAYABLE_VERSION` so prerelease tags such as
  `0.3.0-rc1` can be shown in About, `--help` / `--version` and package names
  without changing the numeric `QNAPI_VERSION`.
- `qnapic --version` / `-v` prints `QNapi <displayable version>` and exits 0.

### Changed

- Rebranded project links, issues and binary packages to
  https://github.com/MikoWhy91/qnapi. Original authorship remains credited to
  Piotr Krzemiński and the upstream QNapi contributors.
- Ported to Qt 6 (6.2 or newer; 6.8 in CI). Qt 5.15 remains supported.
- Replaced qmake with CMake 3.16+.
- Packaging: Debian package depends on `qt6-qpa-plugins`; NSIS installer is
  Unicode and no longer needs the nsProcess plugin; AppImage is built with
  linuxdeploy; Windows and macOS 7-Zip and MediaInfo binaries are downloaded
  by a pinned `scripts/fetch_deps.sh` instead of being committed.
- Standalone command-line binary `qnapic` (upstream #120, previously landed
  after 0.2.3 on upstream's 0.2.4-snapshot).
- Subtitles whose hash does not match the video are marked as possibly not
  matching and are never auto-downloaded (including when there is only one
  result). Search continues to other engines and to the backup language.
  Possibly-not-matching results are still offered in the list at the end.
  CLI quiet/`-d` mode skips those files instead of downloading them.
- CLI exit code **6** (`EC_SUBTITLES_NOT_FOUND`) for files skipped because
  nothing matched the hash, and a non-zero status for a failed download (plain
  "not found" previously exited 0).

### Removed

- Travis CI and AppVeyor configs, and dead badges/links that pointed at the
  unmaintained upstream project.
- The libmaia XML-RPC client and the legacy OpenSubtitles.org XML-RPC engine.
- Committed 7-Zip and MediaInfo binaries (replaced by `scripts/fetch_deps.sh`).
- qmake `.pro` / `.pri` project files.

### Fixed

- Encoding auto-detect calling the wrong conversion overload, and leftover
  UTF-8 BOM when converting UTF-8+BOM to UTF-8 (upstream #200).
- Memory-safety issues found with ASan: dangling post-processing config
  reference (stack-use-after-scope) and uninitialized SRT timestamps.
- Napisy24 searches for files larger than 2 GiB (upstream #178).
- Use of system directory separators (upstream #187).
- Backup language being forced to English (upstream, after 0.2.3).
- `remove_words_enabled` applied consistently (upstream #135).
- Tray icon uses `qnapi-panel` when available (upstream #131 / #138).
- Scrollbar in the About dialog when needed (upstream #139).
- Missing include for Qt 5.11 (upstream #148; superseded by the Qt 6 port).

### Packaging notes

- Windows packages ship OpenSSL 3 DLLs (`libssl-3-x64.dll`,
  `libcrypto-3-x64.dll`) and `tls/qopensslbackend.dll` so the HTTPS-only
  OpenSubtitles engine can connect.
- Linux `.deb` needs `qt6-qpa-plugins` at runtime for the xcb platform plugin
  and TLS backends.
- GitHub Release assets cannot contain `~`, so a prerelease `.deb` is uploaded
  as `qnapi_0.3.0.rc1-1_amd64.deb` while the package version inside remains
  `0.3.0~rc1-1` (so it sorts before `0.3.0-1`).

## [0.2.3] - 2017-05-19

Last upstream release ([QNapi/qnapi](https://github.com/QNapi/qnapi)).
Earlier history is in [`doc/ChangeLog`](doc/ChangeLog) (Polish).

### Added

- UI language selection (English / Polish / Italian).
- Split into `libqnapi` and a GUI.
- CLI flags for target subtitle format and extension (#65).
- Linux x86_64 AppImage.

### Changed

- Rebuilt application configuration subsystem.

### Fixed

- Loss of colour information during subtitle conversion (#100).

[Unreleased]: https://github.com/eagleeyetom/qnapi/compare/0.3.1...HEAD
[0.3.1]: https://github.com/eagleeyetom/qnapi/compare/0.2.3...0.3.1
[0.3.0]: https://github.com/MikoWhy91/qnapi/compare/e8e31be...0.3.0
[0.2.3]: https://github.com/QNapi/qnapi/releases/tag/0.2.3
