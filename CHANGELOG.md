# Changelog

## v0.5.0-beta

### Description

**Unreleased**

### Added
- `ceng new <name>` to create a project from XML and CSS templates.
- Custom `cubic-bezier(...)`, `ease-in`, `ease-out`, and `ease-in-out` background transitions.
- Lua 5.4 integration as the foundation for CyScript.
- Lua button handlers matched by XML button ID.
- Tests for Lua script loading and button clicks.
- CLI `ceng new`, `ceng build`, and `ceng run` added to create, build and run apps. (works only for macOS and Linux so far)

## v0.4.0-stable

### Description

**Released** January 1, 2027

- Colors, visual changes, UI libraries.

### Added
- Colorful CLI!!
- Small improvements.
- Portable `ceng-ui` foundation with button layout, click handling, and draw commands.
- `ceng-sdl3-ui` adapter for SDL3 input and rendering.
- Manual UI test app, available through the `ceng-ui-test` build target.
- `ceng-ui-xml` and `ceng-ui-style` foundations for web-like ui format.
- `button:active` as an alias for `button:pressed` in UI styles.
- Added labels with text-color styling.
- Added `background-color` as an alias for `background` in UI styles.
- Added timed button background-color transitions with `ease` and `linear` easing.

### Fixed
- Fix asset artifacts contained `ceng.icns` and `ceng_source` image files in release.

### Changed
- Sources and headers are organized into `cli/`, `core/`, and `studio/`
modules under `src/` and `include/`.

## v0.3.1-stable

### Description

**Released:** December 23, 2026

- App bundles, bug fixes, and CLI expansions.

### Added
- macOS app shortcut that starts `ceng studio`
- Icon package `.icns` in `/source` for macOS
- Early stages for write and template file handling

## v0.3.0-stable

### Description

**Released:** December 17, 2026

- Refactoring and extending CLI commands.

### Added 
- New CLI command `ceng --shell` and `ceng -s` for dedicated shell mode with provided controls for it. (introduced in v0.3.0-nightly)
- New CLI command `ceng downgrade` to get older stable release version and also updated `ceng upgrade` to support tags: `-nightly`, `-alpha`, `-beta`, `-rc`. without a flag, `-stable` used by default
- Homebrew install with `brew install Dr9nja/tap/ceng`!

### Fixed
- Fixed Windows version of a build, when `ceng update` was returning "Error! Unsupported protocol."

### Special thanks!!

- <a href="https://github.com/nekit00"><img src="https://github.com/nekit00.png?size=32" width="32" alt="@nekit00"></a> [@nekit00](https://github.com/nekit00) — Tested the Windows CLI

## v0.2.0.5-stable

> [!WARNING]
> Deprecated: This version is no longer supported. It cannot be downloaded as a downgrade or restored from a local backup.

### Description

**Released:** December 15, 2026

- Several improvements that i did not included in the previous release.

### Fixed
- Fixed inconsistent download size units: the `ceng update` progress bar and completion summary now both use KiB or MiB consistently.
- Fixed version normalization so `ceng update` correctly reports that it is up to date when the installed and latest versions match.

## v0.2.0.4-stable

> [!WARNING]
> Deprecated: This version is no longer supported. It cannot be downloaded as a downgrade or restored from a local backup.

### Description

**Released:** December 15, 2026

- This is the first public release of Cypher Engine!!!

### Added
- C++20 CLI executable built with CMake.
- Cross-platform binaries for Linux, macOS, and Windows.
- AMD64 and ARM64 release assets.
- `ceng --version` and `ceng -v` commands.
- `ceng read -file <path> [-key <hex>]` file reading command.
- Automatic `.cypk` package detection and package parsing.
- `.cypk` package metadata output, including name, engine version, build number, and assets.
- SDL3-powered `ceng studio` command.
- `ceng update` command for checking and downloading new releases.
- GitHub release-channel support for nightly, alpha, beta, rc, and stable builds.
- KiB/MiB download progress output.
- Windows, macOS, and Linux executable self-replacement handling.
- SHA-256 checksum files for every release asset.
- GitHub Actions CI and tag-based release automation.
- Static SDL3 linking for portable macOS and Windows-style release builds.
- ASCII Cypher Engine CLI logo and platform-aware version output.

### Notes
- The Linux release asset is currently larger because it includes a broader set of system and graphics dependencies :P
