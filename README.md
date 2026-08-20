# swift-config-wizard

A standalone configuration wizard for [swift-project/pilotclient](https://github.com/swift-project/pilotclient).

Upstream's own configuration wizard (`CConfigurationWizard`) starts with a legal-disclaimer page, uses
internal jargon for page titles, never surfaces flight-network configuration at all (you have to find
Settings → Servers yourself after install), and has no per-simulator path setup step. This tool gives
swift users a better wizard **without** forking swift or asking them to switch clients: install this
small program, point it at an existing swift installation, and it configures that installation in
place, using swift's own settings/cache format.

## How it works

`swiftconfig` links a pinned copy of upstream pilotclient's `misc`/`core`/`gui` libraries and redirects
their cache root, at startup, to whichever swift installation you pick - via the public (if lightly
documented) `swift::misc::setMockCacheRootDirectory()` entry point. Every wizard page after that point
is the real swift component (`CFirstModelSetComponent`, `CSettingsHotkeyComponent`, DB data loading,
model scanning, hotkey/joystick capture, ...), operating on the target installation exactly as if swift
itself had started with that redirected root. Nothing about swift's settings/cache format is
reimplemented.

See the project plan for the full architecture rationale, the two-stage startup design, and the risks
this depends on (in particular: `setMockCacheRootDirectory` is public and used by upstream itself for
unit tests, but its doc comment says "for testing purposes" - see `src/main.cpp` and
`src/installpickerdialog.h` for how that's handled).

## Repository layout

```
third_party/pilotclient/   # submodule -> swift-project/pilotclient, pinned to a release tag
src/
  main.cpp                 # two-stage startup: pick install -> redirect cache root -> normal swift init
  installpickerdialog.*     # stage-1 install picker + running-instance detection + version check
  configwizard.*             # wizard shell (ported from a private fork's UX rework, de-branded)
  pages/
    serverspage.*            # flight-network editor, built fresh against upstream CServer/CServerList
    configsimulatorcomponent.*       # simulator selection (checkboxes only)
    configsimulatorsetupcomponent.*  # per-simulator path setup (wraps upstream's own settings component)
    firstmodelsetcomponent.*         # model set overview + guided per-simulator creation wizard
    copysettingsandcachescomponent.* # import settings/caches from a previous swift install
translations/
  swiftconfig_zh_CN.ts       # seeded from a private fork's zh_CN translations by context reuse
```

Everything in `src/pages/` except `serverspage.*` is ported from a private fork that had already reworked
this wizard's UX; the fork's changes are disentangled from its (private, FSD-autodiscovery-specific)
network data model, which this project deliberately does not use - `serverspage.*` is a fresh
implementation against upstream's plain `CServer`/`CServerList`/`CFsdSetup` types instead, editable by
any upstream swift build. Everything else not listed above (data loading, model copy, xswiftbus/terrain
probe install, hotkeys) is upstream's own `gui` component, used completely unmodified.

## Building

Requires the same toolchain as pilotclient itself: CMake ≥ 3.26, Qt 6 (Core/Widgets plus whatever
`gui`/`core`/`misc` need - see `third_party/pilotclient/CMakeLists.txt`), Conan 2.x, and a C++17 compiler.

```bash
git submodule update --init --recursive

# Conan deps: resolves against pilotclient's own conanfile.py (opus, libsodium, libevent,
# nlohmann_json, +dbus/expat on non-Linux) - we don't duplicate it.
conan profile detect
conan install third_party/pilotclient --output-folder=build_conan --deployer=full_deploy \
    -pr=third_party/pilotclient/ci/profile_linux --build=missing   # or profile_win / profile_mac

cmake -B build -DCMAKE_BUILD_TYPE=RelWithDebInfo \
    -DCMAKE_TOOLCHAIN_FILE=build_conan/build/RelWithDebInfo/generators/conan_toolchain.cmake
cmake --build build --target swiftconfig --parallel
```

On Linux, `libdbus-1-dev` and `pkg-config` must be installed system-side (upstream's `cmake/dbus`
resolves dbus via pkg-config there, not conan).

### CMake options this project sets (not user-configurable)

We force several of pilotclient's own build options off before `add_subdirectory`-ing it, to avoid
building anything beyond the 6 libraries `swiftconfig` actually links (`misc`/`core`/`gui`/`input`/
`sound`/`config`) and - more importantly - to avoid a dependency on `swift-project/externals`, a
**private** repo gated by a GitHub PAT secret that upstream's own CI needs for `VATSIMAuth` and the
X-Plane SDK:

- `SWIFT_VATSIM_SUPPORT=OFF` - `VATSIMAuth` is used exclusively inside `CFSDClient`'s protocol
  implementation (cleanly `#ifdef`-guarded), which this tool never constructs. Confirmed by reading
  `fsdclient.cpp`/`.h` directly, not assumed.
- `SWIFT_BUILD_XSWIFTBUS=OFF` and all `SWIFT_BUILD_*_PLUGIN=OFF` - we don't build or ship any simulator
  plugin; `CInstallXSwiftBusComponent` (used unmodified) only *installs* a downloaded xswiftbus package,
  it doesn't need xswiftbus to have been built from source.
- `SWIFT_BUILD_SAMPLES/UNIT_TESTS/DOCUMENTATION=OFF` - not needed for this tool.

See `CMakeLists.txt` for the full list and reasoning inline.

### Translations

```bash
cmake --build build --target update_translations   # re-extract strings -> translations/swiftconfig_zh_CN.ts
cmake --build build --target release_translations  # compile .ts -> .qm
```

`update_translations` scans both `src/` and the specific upstream `gui/components/*.cpp|*.ui` files we
reuse unmodified (see `CMakeLists.txt`) - those files' own `tr()` contexts (e.g. `CSettingsHotkeyComponent`)
have to be captured too, or their strings would never make it into the `.ts`.

## Status / what's verified vs. not

This project was built by reading pilotclient's actual source at the pinned tag (not assumed from the
fork or from memory) for every API surface it touches - `CApplicationInfo`/`CApplicationInfoList`,
`CServer`/`CServerList`/`CFsdSetup`/`CEcosystem`, the settings-cache freeze guard in `valuecache.cpp`,
etc. It has **not** been compiled: no C++/Qt6/Conan toolchain was available in the environment this was
built in. Two things from the project plan still need to happen on a machine with a real swift
installation and a working toolchain, before this is trustworthy:

1. **The core architecture bet**: that `setMockCacheRootDirectory()` really does transparently
   redirect every downstream cache/setting read and write, with no other swift-owned directory getting
   touched. Concretely: run `swiftconfig --datadir <path-to-a-real-swift-install>`, change a setting
   (e.g. add a server), quit, and diff `<path>/settings/core/network/trafficservers.json` - and confirm
   nothing appeared under this tool's own `org.swift-project/<its-own-exe-path>/` besides logs and
   `appinfo.json`.
2. **A full compile.** Beyond the obvious (typos, include misses), the specific things most likely to
   need a fix once a compiler is available: the exact JSON key casing swift's metaclass-based JSON mixin
   produces (assumed to equal the `SWIFT_METAMEMBER` argument names, based on reading
   `mixin/mixinjson.h`, but not exercised), and whatever `lupdate` actually produces for translation
   *context* names for classes nested in `swiftcfg::pages` (assumed to match the bare class name, as it
   does for the reused upstream/fork contexts already in `translations/swiftconfig_zh_CN.ts`, but Qt's
   context-qualification heuristic isn't fully deterministic across versions).

## Not yet done

- **The packaging pipeline in `.github/workflows/build.yml` has never actually run.** It stages a
  `bin/` + `share/` sibling layout (required - see the comment in the workflow above the packaging
  steps), then runs `windeployqt` / `macdeployqt` / `linuxdeploy --plugin qt --output appimage` to
  produce `swiftconfig-windows-x64.zip`, `swiftconfig-macos-arm64.zip`, and a Linux AppImage on every
  push to `main` (published as a rolling `latest` GitHub release) and on `v*` tags (a real release).
  This is the least-verified part of the whole project - built from documented tool conventions and
  from pilotclient's own (differently-shaped) deploy scripts, not from a working local build, since no
  toolchain was available in the environment this was built in. Expect to need 1-2 rounds of fixing
  against actual CI failures the first time it runs; that's normal for a new packaging pipeline even
  with a working local build, not a special caveat here. Likely failure points, roughly in order of
  suspicion: exact `conan full_deploy` folder naming for locating opus/libsodium/dbus (the workflow
  uses `find` by filename specifically to avoid hardcoding this, but the search roots could still be
  wrong), whether `linuxdeploy`'s `--output appimage` needs an AppStream metainfo file we didn't
  provide, and windeployqt/macdeployqt flag compatibility with Qt 6.11.
- **The regression scripts** the project plan calls for (asserting the cache-root redirect lands in the
  target install, and diffing written JSON against golden files) - these need a real swift installation
  to run against, so they weren't written speculatively; see "Status" above for the manual version of
  that check.

## License

GPL-3.0-or-later, matching pilotclient.
