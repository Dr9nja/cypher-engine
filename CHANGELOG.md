# Changelog

## v0.2.0.4-stable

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
