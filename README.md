# cypher-engine — a custom game engine

Cypher Engine (ceng) is a custom 2D game engine written in C++ and built using CMake.

> [!NOTE]
> Cypher Engine is currently in early development. Features and plans are subject to change.

## About

An engine that is written using C++

While primarily a 2D engine, experimental 3D capabilities and optional Lua-inspired scripting (CyScript) are also planned.

## Platform support

The goal is to be anyOS, but macOS is currently the primary development platform.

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
./build/ceng --version
./build/ceng read -file <path> [-key <hex>]
./build/ceng studio"
```

## Plans

- [x] Custom `.cyph` asset packages and encryption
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

- 11.12.26: 0.1.1 version released, featuring first version of file reader along side with own CLI commands.
- 14.12.26: Version 0.1.2 released, featuring a `.cypk` file reader and refactored CLI execution.

;3