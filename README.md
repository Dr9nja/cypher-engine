# cypher-engine — a custom game engine

<img width="256" height="256" alt="cypher-engine-logo" src="https://github.com/user-attachments/assets/39b73a35-38ae-40e7-81d5-f29f1ab52773"/>

## Cypher Engine (ceng) is a custom 2D game engine written in C++ and built using CMake.

> [!NOTE]
> Cypher Engine is currently in early development. Features and plans are subject to change.

## About

An engine that is written using C++

While primarily a 2D engine, experimental 3D capabilities and optional Lua-inspired scripting (CyScript) are also planned.

## Platform support

The goal is to be anyOS (Cross-OS), but macOS is currently the primary development platform.

## Where or how can I install it?

**macOS and Linux (Homebrew)**

If you have [Homebrew](https://brew.sh) installed, run:

```bash
brew install Dr9nja/tap/ceng
```

If Homebrew asks you to trust the formula, run:

```bash
brew trust --formula dr9nja/tap/ceng
```

**Manual installation**

You can download the latest precompiled binaries for your platform from the [Cypher Engine Releases page](https://github.com/Dr9nja/cypher-engine/releases).

## Currently developed

- Refactoring and extending CLI commands and their functionality.

## Plans

- [x] Custom `.cypk` asset packages and encryption
- [x] Update packages using CLI command
- [x] Backup system so user can get back to the version they had before update
- [ ] Be able to download via Homebrew/Winget (Winget remains)
- [ ] Native graphics backends for macOS, Linux and Windows
- [ ] Native C++ game development API
- [ ] 2D rendering, physics and audio
- [ ] Extended CLI and development tools

### Experimental

- [ ] CyScript — Lua-inspired C++ scripting integration
- [ ] Custom vector and matrix library
- [ ] Experimental 3D rendering
- [ ] Wavefront `.obj` model support

## Development

Development details and full release history are maintained in
[CHANGELOG.md](./CHANGELOG.md).

>;3