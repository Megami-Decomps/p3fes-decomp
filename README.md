# Shin Megami Tensei: Persona 3 FES

[![p3fes-code]][p3fes-progress] [![p3fes-executable]][p3fes-progress]
[![p3fes-matching]][p3fes-progress] [![p3fes-linked]][p3fes-progress]

[p3fes-code]: https://img.shields.io/endpoint?url=https%3A%2F%2Fmegami-decomps.github.io%2Fp3fes-decomp%2Fbadges%2Fgame_code.json
[p3fes-executable]: https://img.shields.io/endpoint?url=https%3A%2F%2Fmegami-decomps.github.io%2Fp3fes-decomp%2Fbadges%2Fexecutable.json
[p3fes-matching]: https://img.shields.io/endpoint?url=https%3A%2F%2Fmegami-decomps.github.io%2Fp3fes-decomp%2Fbadges%2Fmatching.json
[p3fes-linked]: https://img.shields.io/endpoint?url=https%3A%2F%2Fmegami-decomps.github.io%2Fp3fes-decomp%2Fbadges%2Flinked.json
[p3fes-progress]: https://megami-decomps.github.io/p3fes-decomp/

A work-in-progress **matching decompilation** of *Shin Megami Tensei: Persona 3 FES* for the
PlayStation 2 (NTSC-U). The goal is to understand and document how the game works by
reconstructing readable source code from its retail binary. Matching builds verify the
reconstruction against the original executable, byte for byte.

> [!IMPORTANT]
> **This is a binary reconstruction and analysis project for understanding and documenting how
> the game works. You cannot use this repository to play the game; it is not a port.**
>
> Building requires your own lawfully obtained copy of the game. The retail executable is
> extracted locally from your copy. Disc images and retail executables are not included.

## Status and versions

Unfinished functions use assembly extracted from the original executable, so a matching build
does not mean the decompilation is complete. A function whose C is not yet byte-exact or not
yet plausible keeps its retail bytes in the linked image while its source, names and types are
still being recovered.

| Version | Game | Serial | ELF SHA-1 |
|---|---|---|---|
| `p3fes` | Persona 3 FES (USA) | `SLUS_216.21` | `3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb` |

The ELF is 9,096,860 bytes, a stripped MIPS R5900 Emotion Engine executable. Game and engine
code is built with Metrowerks CodeWarrior for PS2 `mwccps2.exe` build `3.0.1b210-060308` at
`-O2 -Iinclude`; the CRI ADX middleware and the SDK/runtime archives were built by other tools,
recorded per unit in `config/compilers.txt` and explained in [Toolchain](docs/toolchain.md).

The build is verified: `ninja` relinks the split objects, splices the result into the retail
ELF wrapper and checks `build/SLUS_216.21` against the retail SHA-1; a checksum mismatch fails
the build.

Progress is counted in bytes: the share of the retail function bytes whose function reports
`MATCH` in `tools/verify.py`. At the [`progress/metrics.json`](progress/metrics.json) snapshot:

| | Function bytes matched | Functions matched |
|---|---:|---:|
| Game code (first-party C) | **99.79%** (3,443 of 3,450 KiB) | 8,238 of 8,245 (99.9%) |
| Whole executable | **74.80%** (3,553 of 4,750 KiB) | 10,247 of 14,049 (72.9%) |

The rest of the executable is vendor code: the RenderWare library, the CRI ADX/Sofdec
middleware, the SDK and the compiler runtime archives. 8.45% of its bytes match. The
RenderWare library units (`src/rw/b119`) keep every function's name and signature but link
from retail's bytes, pending a clean-room decompilation from the binary
([vendor code](docs/vendor-code.md)). Of the 8,291 essential
Persona-specific functions 8,242 match (99.409%) and 8,241 are linked from C (99.397%);
across the whole executable 9,396 of 14,050 functions are linked from C (66.875%). The badges
above read the generated snapshots in `progress/`, published to
<https://megami-decomps.github.io/p3fes-decomp/>, and `python tools/progress.py
--validate-dir progress --readme README.md` checks them; [Reading progress](docs/progress.md)
explains what each figure counts and how to regenerate it.

## Quickstart

Requirements:

- Windows (Git Bash or MSYS2) is the development host; Linux x86-64 or WSL2 works too, with
  the CodeWarrior tools running under [wibo](https://github.com/decompals/wibo).
- Python 3.10+, `git` and [`ninja`](https://ninja-build.org/).
- GNU MIPS little-endian binutils with R5900 support: `mipsel-linux-gnu-as` and
  `mipsel-linux-gnu-objcopy` (`binutils-mipsel-linux-gnu` on Debian/WSL).
- The CodeWarrior PS2 toolchain `mwcps2-3.0.1b210-060308`, including `mwccps2.exe` and
  `mwldps2.exe`. It is a third-party package that this repository neither stores nor links to:
  you supply it. Keep the package folder intact: it holds the FLEXlm DLLs (`LMGR326B.DLL`,
  `LMGR8C.DLL`) the Windows executables load, and `mwldps2.exe` is looked up beside `mwccps2.exe`.
  The toolchain table in [ci-byte-match.md](docs/ci-byte-match.md) names the public release the CI
  draft downloads its pinned copy of this package from (and of ee-gcc 2.96, which only verifying the
  CRI units needs).
- Your own retail `SLUS_216.21`: the game's executable, an ELF of 9,096,860 bytes that sits in the
  root of the disc (named by `BOOT2` in its `SYSTEM.CNF`). Copy that one file out of your disc or
  disc image with any tool that reads PS2 discs; the disc image itself is not used.

```sh
git clone https://github.com/Megami-Decomps/p3fes-decomp.git
cd p3fes-decomp
python -m pip install -r requirements.txt

# Point the ignored local config at your toolchain and your executable
# (JSON: use forward slashes, or double the backslashes):
cat > tools/verify_config.local.json <<'JSON'
{ "mwcc": "path/to/mwcps2-3.0.1b210-060308/mwccps2.exe",
  "retail_elf": "path/to/your/SLUS_216.21" }
JSON

python configure.py
ninja
```

`P3_MWCC` and `P3_RETAIL_ELF` set the same two paths from the environment.
`python configure.py` extracts `image.bin` from your executable, splits it with splat on the
first run (a couple of minutes) and writes `build.ninja`. `ninja` compiles the decompiled C,
assembles the rest of the image, links, splices into the retail ELF wrapper and checks
`build/SLUS_216.21` against `config/checksum.sha1`; the check is silent when the bytes match
and prints `build/SLUS_216.21: FAILED` otherwise. Re-run `configure.py` after adding or
removing a source file or changing a `NONMATCHING` marker.

A successful `ninja` ends with `loadable image sha1: ... OK` and `SLUS_216.21 sha1: ... OK`.
A first `configure.py` took about 2 minutes and a first `ninja -j2` about 13 minutes on a Windows
host with the binutils run through WSL (building.md describes a native build, about 5 minutes).

For one function's claim, run `python tools/verify.py <file.c>`. Without arguments it checks every
function. A clone that has only the b210 compiler (the quickstart) cannot compile the CRI ADX units,
which need ee-gcc 2.96 ([toolchain](docs/toolchain.md)): their functions report `SKIPPED`, which is
not a failure and never a match, and `verify.py` exits 0 when everything it could compile matches or
is a known `NONMATCHING`. [Building](docs/building.md)
lists every target, the generated files and checksum troubleshooting; the
[toolchain notes](docs/toolchain.md) explain the compilers, the assembler and the units built
by other tools.

## Documentation and contributing

Start with the [contribution guide](docs/CONTRIBUTING.md): it covers setup, the matching rules,
the plausibility gate and the merge gates. Pick a marked function, replace the retail assembly
fallback with readable C, and verify that `tools/verify.py` reports `MATCH` for it while `ninja`
still produces a byte-identical executable.

A change is merged only when every gate is green: `python tools/verify.py` (no status
changes elsewhere), `ninja plausibility`, `ninja lint`, `ninja reloc`, `ninja literals`,
`ninja defuse`, `ninja data`, `ninja returns`, and `python configure.py && ninja` for the checksum
([Building](docs/building.md#gates-on-a-clone-without-the-extra-compilers) says what they do without ee-gcc).

The [documentation index](docs/README.md) lists every reference, including
[reading progress](docs/progress.md), the [matching levers](docs/matching-levers.md), the
[recovery playbook](docs/recovery_playbook.md), [linking](docs/linking.md), the
[translation units](docs/tu_split.md) and the [vendor code](docs/vendor-code.md) policy.
[AGENTS.md](AGENTS.md) holds the working rules for automated contributors;
[CLAUDE.md](CLAUDE.md) points at it.

## Project layout

```text
configure.py  writes build.ninja (ignored); runs splat when its inputs change
config/       splat config, symbol maps, per-unit compilers and flags, retail checksum
tools/        build, split, verification, recovery and report utilities
src/          decompiled C
include/      headers and assembly macros
asm/          committed macros; generated assembly and chunks are ignored
docs/         contributor guide, reference pages and recovery notes
progress/     generated match and link snapshots the badges read
build/        ignored build outputs, objects and reports
```

## Legal

The game and its assets are copyright Atlus and are not distributed here. This repository
contains only analysis and reconstruction: no executables, disc images, models, textures,
audio or other assets from the game, and no third-party SDK source or headers. Building
requires your own lawfully obtained copy of *Shin Megami Tensei: Persona 3 FES* (NTSC-U,
`SLUS_216.21`), from which the retail executable is extracted locally; that file and the
extracted image are gitignored.

Code in this repository is CC0-1.0 ([LICENSE](LICENSE)), except `tools/mwccgap`, which carries
its own MIT licence.

## Acknowledgements

- [snaku/Persona3-FES-Decompilation](https://github.com/snaku/Persona3-FES-Decompilation) and
  its contributors: the upstream decompilation this project began from.
- The [Persona 4 decompilation](https://github.com/Raikaru/Persona4-Decompilation), the same
  author's project, and its contributors: twin functions, compiler evidence, matching levers and
  tools carried over to the shared toolchain. Its CRI ADX/Sofdec reconstructions (names and layouts established against other PS2
  builds that link the same middleware) are the source of the ported units under `src/cri` and
  of the reconstructed declarations under `include/cri`.
- The [Megami-Decomps](https://github.com/Megami-Decomps) matching rules, documentation
  structure and tooling conventions this repository follows, as set out in
  [smt3-decomp](https://github.com/Megami-Decomps/smt3-decomp) and
  [dds-decomp](https://github.com/Megami-Decomps/dds-decomp).
- [splat](https://github.com/ethteck/splat),
  [spimdisasm](https://github.com/Decompollaborate/spimdisasm),
  [m2c](https://github.com/matt-kempster/m2c),
  [objdiff](https://github.com/encounter/objdiff),
  [decomp-permuter](https://github.com/simonlindholm/decomp-permuter),
  [wibo](https://github.com/decompals/wibo) and
  [mwccgap](https://github.com/mkst/mwccgap) (MIT, Mark Street).
