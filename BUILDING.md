# Building NOCLIP

The build makes three files in `build/`:

| File | What |
| --- | --- |
| `felucca.bin` | the firmware app |
| `loader/ota.bin` | the update loader |
| `felucca.fwsc` | the installable package (app + loader) |

## Windows (WSL)

`INSTALL-NOCLIP.bat` (`INSTALL-NOCLIP.bat 12` or `16` for more voices) runs `build-noclip.ps1`:
it builds in the WSL distribution `MinUI-Build` with the JieLi toolchain at
`/root/fm1-codex-deps/jieli/toolchain` (SLOOP's setup; edit the `build_windows.py` line of
`build-noclip.ps1` if yours differ), makes the site and opens the installer on
`http://localhost:8767/webapp/installer/` (SLOOP uses 8766). It needs Python 3 with Pillow on
Windows and the three SDK files (below) in `build/deps/ac79`: the first run copies them from a
SLOOP folder next to this one (`..\sloop-fm1`, `..\SLOOP`) or from `CLIPPER_SDK`.
`OPEN-EDITOR.bat` serves the editor of the last build on the same port.

## Prerequisites (macOS)

- Python 3 with Pillow: `pip3 install Pillow`
- Docker Desktop. The JieLi toolchain is Linux x86-64 only; the build runs each tool in a
  `linux/amd64` `debian:bookworm-slim` container (Rosetta on Apple silicon). Keep the source
  tree in a folder Docker can share, e.g. under `/Users`.
- The JieLi Linux toolchain (clang 4.0.1 for pi32v2, from JieLi's package server):

  ```
  tools/get_toolchain.sh            # installs to ~/.jieli/toolchain
  ```

- The JieLi AC79 SDK (Apache-2.0). The package uses three of its files
  (`cpu/wl82/tools/uboot.boot`, `cfg_tool.bin`, `cfg/eq_cfg_hw.bin`); they are not part of this tree.

  ```
  git clone --depth 1 --branch AC79NN_SDK_V1.2.1_2023-12-13 \
      https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK.git ~/fw-AC79_AIoT_SDK
  ```

- Node.js (optional, for the web tests).

On Linux x86-64 the toolchain runs natively and Docker is not needed.

## Build

```
sh build.sh
```

`JIELI_TOOLCHAIN` and `AC79_SDK` override the default locations
(`~/.jieli/toolchain`, `~/fw-AC79_AIoT_SDK`).

## Versions and releases

The [VERSION](VERSION) file sets the firmware version. After changing it, run
`python3 tools/sync_version.py` and review the diff. Check consistency with
`python3 tools/sync_version.py --check`.

For a versioned local package, run `sh build.sh --release "$(cat VERSION)"`.
This writes `build/noclip-X.Y.Z.fwsc` with the fixed identity `FM-1_0000`.
Use the standard build above for the test and installer commands below.

The [release workflow](.github/workflows/release.yml) builds and tests the tagged
sources, publishes the package and deploys the site. See [Publication](README.md#publication).

## Tests

```
tests/run_tests.sh
```

Runs the host tests (flash storage, user presets, MIDI parser, update entry, update
loader, every synth engine and page, the modulation matrix, the MOD SEQ, the filter models,
VINTAGE, the tunings, the arpeggiator, both cores, a click test of the whole mix, project
formats, the groovebox's 4-track mix, the regression suite, the command-line installer)
and, with Node.js, the web page tests. `HOST_ONLY=1` skips what needs the JieLi toolchain. Run it after `sh build.sh`
(it uses `build/` and needs `AC79_SDK` set as for the build).

The regression suite (`tests/regress.c`, built as the groovebox, `CLIPPER_SYNTH 0`) renders
each of its 13 engines and their presets and compares a hash of each render with
`tests/golden.txt` (the synth's own engines and presets have their own tests: `synth*_test`,
`hybrid_test`, `wave_test`, `clean_test`...); it also checks levels, voices and the CPU
cost (`tests/cpu_baseline.txt`, `tests/target_budget.txt`). The host CPU cost is relative
to the idle + drums mix, counted by the kernel on macOS and under callgrind on Linux when
valgrind is installed (exact, about 45 s more); without either it is timed, a rough check.
After an intended change of the sound, `GOLDEN_UPDATE=1 sh tests/run_tests.sh` rewrites
the hashes; `BUDGET_UPDATE=1` does the same for the cost files.

## Install

On Windows, `INSTALL-NOCLIP.bat` builds and opens the web installer (Chrome or Edge). The
`.fwsc` of each release is on the GitHub releases page.

From the command line (needs `pip3 install mido python-rtmidi`):

```
python3 tools/fm1_install.py build/felucca.fwsc
python3 tools/fm1_install.py --info          # identity of the connected FM-1
```

Or, to install your own build from the web installer, make a local copy of the site and open it from `localhost`
(Web MIDI needs a secure context):

```
python3 web/make_site.py build/felucca.fwsc "$(cat VERSION)" build/noclip-site
python3 -m http.server 8767 --bind 127.0.0.1 --directory build/noclip-site
# open http://127.0.0.1:8767/webapp/installer/
```

Back up your data using the editor before installing.
