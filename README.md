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

## Building

Requirements:
- C++20 compatible compiler
- CMake 3.20 or newer

```bash
cmake -S . -B build
cmake --build build
```

## CLI usage

```bash
ceng --version
ceng read -file <path> [-key <hex>]
ceng studio
ceng update
```

## Currently developed

- make CLI command `ceng update` to request this repository for an update.

## Plans

- [x] Custom `.cypk` asset packages and encryption
- [x] Update packages using CLI command
- [ ] Be able to download via Homebrew/Winget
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

;3