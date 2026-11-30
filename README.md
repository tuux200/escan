<div align="center">

# escan

**Fast, cross-platform ELF analyzer — a modern alternative to `readelf`.**

[![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C?logo=cplusplus&logoColor=white)](https://isocpp.org/)
[![CMake](https://img.shields.io/badge/CMake-3.20%2B-064F8C?logo=cmake&logoColor=white)](https://cmake.org/)
[![Linux](https://img.shields.io/badge/platform-Linux-FCC624?logo=linux&logoColor=black)](https://www.kernel.org/)
[![macOS](https://img.shields.io/badge/platform-macOS-000000?logo=apple&logoColor=white)](https://www.apple.com/macos/)
[![Windows](https://img.shields.io/badge/platform-Windows-0078D6?logo=windows&logoColor=white)](https://www.microsoft.com/windows/)
[![License: MIT](https://img.shields.io/badge/license-MIT-green.svg)](LICENSE)
[![Version](https://img.shields.io/badge/version-1.2.0-blue.svg)](https://github.com/tuux200/escan/releases)

**English** | [Русский](ru/README.md) | [English (en/)](en/README.md)

</div>

## Table of contents

1. [About project](#1-about-project)
2. [Features](#2-features)
3. [Requirements](#3-requirements)
4. [Build](#4-build)
5. [Usage](#5-usage)
6. [Project structure](#6-project-structure)
7. [License](#7-license)

## 1. About project

`escan` is a command line tool for reading and analysing ELF object files —
executables, shared libraries (`.so` / `.dylib` / `.dll`) and relocatable
objects (`.o`). It covers the everyday tasks of GNU `readelf` with a single
portable binary.

Unlike `readelf`, `escan`:

- reads **ELF32 and ELF64** with one build, no `-m` variants and no host
  architecture assumptions;
- handles both **little-endian and big-endian** files, regardless of the host
  byte order;
- works out of the box on **Linux, macOS and Windows** — the same CMake
  project builds everywhere;
- maps every file with `mmap` (`MapViewOfFile` on Windows) and never copies
  file contents into `std::ifstream` buffers;
- demangles C++ symbol names, so `Foo::bar()` is printed instead of
  `_ZN3Foo3barEv`;
- has **no third-party dependencies** — only the C++ standard library and the
  platform mapping API.

## 2. Features

| Flag | Report |
| ---- | ------ |
| `-A`, `--analysis` | ELF header analysis: magic, class, data encoding, version, OS/ABI, type, machine, entry point and header layout |
| `-S`, `--sections` | Section table and name tables (demangled function and symbol names) |
| `-P`, `--segments` | Program segments and segment flags |
| `-n`, `--notes` | Notes, build IDs, ABI tags and GNU properties |
| `-d`, `--dynamic` | Dynamic section, tags and shared object dependencies |
| `-r`, `--relocations` | Relocation sections (`REL`, `RELA`, `RELR`) |
| `-V`, `--versions` | Symbol version definitions, requirements and indexes |
| `-t`, `--section-map` | Section to segment mapping |
| `-e`, `--everything` | Header, sections and segments |
| `-a`, `--all` | Every report |
| `-h`, `--help` | Usage summary |
| `--version` | Version string |

Additional capabilities:

- automatic ELF class detection (`ELFCLASS32` / `ELFCLASS64`) and dispatch to
  the matching parser;
- automatic byte-order detection (`ELFDATA2LSB` / `ELFDATA2MSB`) with
  endian-aware field decoding;
- segment address to file offset resolution for dynamic string tables;
- notes, GNU build IDs, ABI tags and GNU property features;
- dynamic tags, relocation types and symbol version annotations;
- section-to-segment mapping for every program header;
- graceful reporting of stripped and static binaries;
- combined short flags such as `-ASP` and `-anV`;
- one-word invocation: source the bundled `bashrc` and run `escan` from anywhere.

## 3. Requirements

| Component | Version |
| --------- | ------- |
| CMake | 3.20 or newer |
| C++ compiler | GCC 10+, Clang 12+, MSVC 2019+ (C++20) |
| Third-party libraries | none |

## 4. Build

```sh
git clone https://github.com/tuux200/escan.git
cd escan
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

The resulting binary is `build/escan` (`build\escan.exe` on Windows).

The build is fully offline: nothing is downloaded during configuration.

## 5. Usage

```
escan [options] <file>
```

### Options

| Option | Description |
| ------ | ----------- |
| `-A`, `--analysis` | ELF header analysis |
| `-S`, `--sections` | Sections and name tables |
| `-P`, `--segments` | Segments and segment flags |
| `-n`, `--notes` | Notes and GNU properties |
| `-d`, `--dynamic` | Dynamic section and shared objects |
| `-r`, `--relocations` | Relocation sections |
| `-V`, `--versions` | Symbol version information |
| `-t`, `--section-map` | Section to segment mapping |
| `-e`, `--everything` | Header, sections and segments |
| `-a`, `--all` | Every report |
| `-h`, `--help` | Show help |
| `--version` | Show version |

Flags may be combined in any order or packed together (`-ASP`). When no report
flag is given, `-A` is used.

### Examples

```sh
escan -A /bin/ls          # header analysis
escan -S /bin/ls          # sections and function names
escan -P /bin/ls          # segments
escan -n /bin/ls          # notes and GNU properties
escan -d /bin/ls          # dynamic section and .so dependencies
escan -r /bin/ls          # relocations
escan -V /bin/ls          # symbol versions
escan -t /bin/ls          # section to segment mapping
escan -A -S -P ./a.out    # header, sections and segments
escan -ASP ./a.out        # packed form
escan -a ./a.out          # every report
escan --version
```

### Shell integration

Source the bundled `bashrc` to run `escan` as a normal command:

```sh
source ./bashrc
escan -A /bin/ls
```

To enable it permanently, add the `source` line to your `~/.bashrc`.

Sample `-A` report:

```
Magic: 7f E L F
Class: ELF64
Data: 2's complement, little endian
Version: 1 (current)
OS/ABI: UNIX - System V
Type: DYN (Shared object file / PIE)
Machine: AMD x86-64
Entry point address: 0x6d30
Start of program headers: 64 (bytes into file)
Start of section headers: 140328 (bytes into file)
Flags: 0x0
Size of this header: 64 (bytes)
Size of program headers: 56 (bytes)
Number of program headers: 13
Size of section headers: 64 (bytes)
Number of section headers: 31
Section header string table index: 30
```

## 6. Project structure

```
escan/
├── CMakeLists.txt          portable build, no third-party dependencies
├── bashrc                  shell function for the escan command
├── include/
│   ├── Elf.hpp             ELF32 / ELF64 structures, constants and endian helpers
│   ├── ElfParse.hpp        header analysis API
│   ├── NameTables.hpp      sections and name tables API
│   ├── ParseSegments.hpp   segments API
│   ├── Dynamic.hpp         dynamic section API
│   ├── Notes.hpp           notes and GNU properties API
│   ├── Relocations.hpp     relocation sections API
│   ├── Versions.hpp        symbol version API
│   ├── SectionMap.hpp      section-to-segment mapping API
│   ├── Reader.hpp          cross-platform mmap reader
│   └── Cli.hpp             command line entry point
└── src/
    ├── ElfParse.cpp        -A report
    ├── NameTables.cpp      -S report
    ├── ParseSegments.cpp   -P report
    ├── Dynamic.cpp         -d report
    ├── Notes.cpp           -n report
    ├── Relocations.cpp     -r report
    ├── Versions.cpp        -V report
    ├── SectionMap.cpp      -t report
    ├── Reader.cpp          mmap / MapViewOfFile implementation
    ├── cli.cpp             option parsing and dispatch
    └── main.cpp
```

The code is deliberately procedural: free functions, plain structs and
templates over the 32-bit and 64-bit ELF layouts.

## 7. License

Released under the [MIT License](LICENSE).

---

<div align="center">

[![GitHub](https://img.shields.io/badge/GitHub-tuux200%2Fescan-181717?logo=github&logoColor=white)](https://github.com/tuux200/escan)

</div>
