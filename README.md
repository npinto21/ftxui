# p21@npinto21/ftxui@v1

This directory contains a complete Pinto21 module that exposes a terminal UI API built on top of [FTXUI](https://github.com/ArthurSonzogni/FTXUI).

Right now this module is still local to the Pinto21 workspace. It has not been pushed to GitHub yet. The README below is written for that current state, so the commands and tests assume the module lives under:

`modules/npinto21/ftxui`

The current bridge targets FTXUI `v6.1.9`.

## What This Module Provides

Public package:
- `p21.npinto21.ftxui`

Current public API:
- `App()`
- `ScreenInteractive()`
- `Text(value)`
- `VBox(items)`
- `HBox(items)`
- `Border(node)`
- `Render(app, node)`
- `Loop(app)`

Current public constants:
- `Version`
- `Upstream`

## Current State

This module is currently developed inside the Pinto21 workspace.

That means:
- the module source lives in this folder
- the module tests also live in this folder
- the host Pinto21 parser, semantic phase, interpreter, and module tooling are used to validate it
- you should not assume the module is already available from GitHub or from `use p21@npinto21/ftxui@v1`

Before the first push, the normal way to work on this module is:
- edit files in this folder
- prepare the native build locally
- run the module-owned tests locally

## Module Layout

- `module.p21`
  The module manifest. It declares the exported package, upstream dependency, native bridge files, and build inputs.
- `packages/p21/npinto21/ftxui/*.p21`
  The Pinto21-facing API.
- `native/`
  The C/C++ bridge and the module-native runtime hooks.
- `examples/`
  Example Pinto21 programs using this module.
- `tests/semantic/`
  Semantic checks that belong to this module.
- `tests/interpreter/`
  Runtime checks that belong to this module.
- `vendor/FTXUI`
  Optional local development fallback. This is useful while the module is still being developed inside this workspace. It should not be treated as part of the final Git repository by default.

## How Pinto21 Uses This Module

Pinto21 treats this as an external module, not as a core runtime native.

The flow is:
1. `p21mod prepare-module <module.p21>` reads `module.p21`.
2. The tool prepares `.p21/build`, `.p21/repos`, and `.p21/upstreams` inside this module directory.
3. The tool resolves the upstream declared in `module.p21`.
4. If a local `vendor/FTXUI` exists, it may be used as a development fallback.
5. The tool compiles the native bridge and the required upstream C++ sources into a dynamic library:
   `.p21/build/module_native.dylib` on macOS
   `.p21/build/module_native.so` on Linux
6. During semantic analysis and runtime execution, Pinto21 loads that dynamic library with the module-native loader.
7. The loader asks the module for its registry and runtime hooks, then resolves internal packages like `ftxui_native`.

This means the core Pinto21 runtime does not need to link FTXUI directly.

## Host Responsibilities

This module does not define its own parser or semantic analyzer.

Those belong to the Pinto21 host toolchain:
- the Pinto21 lexer and parser read the `.p21` source files shipped by the module
- the Pinto21 semantic phase validates the module API and the programs using it
- the Pinto21 interpreter loads the prepared native library and executes the module

In other words:
- `pinto21` owns parsing, semantic analysis, package resolution, and execution
- this module owns package code, native hooks, bridge code, and build metadata in `module.p21`

That separation matters because a module extends the language runtime, but it does not redefine the language frontend.

## Local Build

From the Pinto21 workspace root:

```sh
make step-modtool
make modprepare-module MODULE_MANIFEST_FILE=modules/npinto21/ftxui/module.p21
```

This prepares the native part of the module locally.

## Module Tests

Tests for this module live inside this module directory.

The current module-owned test files are:
- `tests/semantic/basic.p21`
- `tests/interpreter/basic.p21`

Those tests intentionally use the local package path:
- `use p21.npinto21.ftxui`

That is the correct setup before the module is published, because it allows the module to be validated from its own directory without requiring an external install step.

Run the semantic test from the Pinto21 workspace root:

```sh
./build/bin/pinto21-semantic modules/npinto21/ftxui/tests/semantic/basic.p21
```

Run the interpreter test from the Pinto21 workspace root:

```sh
./build/bin/pinto21 modules/npinto21/ftxui/tests/interpreter/basic.p21
```

The `examples/` directory is for usage examples.
The `tests/` directory is for module-owned validation.

## Example During Local Development

For local development inside this workspace, prefer the local package path:

```p21
package p21

use p21.npinto21.ftxui

@"Module=%ftxui.Version, upstream=%ftxui.Upstream"\

app := ftxui.App()
txt := ftxui.Text("Hello FTXUI")
ui := ftxui.Border(ftxui.VBox([txt]))

ftxui.Render(app, ui)
ftxui.Loop(app)
```

After the module is published and resolved through `p21.mod` and `p21.lock`, a consumer program can instead use:

```p21
use p21@npinto21/ftxui@v1
```

## Notes About `vendor/FTXUI`

For local workspace development, `vendor/FTXUI` is a practical fallback while the automatic upstream flow is still being finalized.

For the standalone Git repository, the preferred model is:
- keep `module.p21`
- keep the Pinto21 package files
- keep the native bridge files
- keep module-owned tests
- let `p21mod prepare-module` download or prepare the upstream dependency into `.p21/upstreams`

That means `vendor/FTXUI` should usually stay out of the final repository unless you intentionally want a vendored distribution model.

## Troubleshooting

If `p21mod prepare-module` fails with an upstream download error:
- check network access
- check that the upstream repository and version in `module.p21` are correct
- if you are working locally in this workspace, confirm that `vendor/FTXUI` exists

If the build fails with missing headers:
- check the `build include ...` entries in `module.p21`
- check that `.p21/upstreams/github/ArthurSonzogni/FTXUI/v6.1.9` was prepared correctly

If the build fails at link time:
- check the `build source ...` and `build glob ...` entries in `module.p21`
- make sure the bridge and all required upstream source files are included

If the semantic phase says a module-native package is invalid:
- run `make modprepare-module MODULE_MANIFEST_FILE=modules/npinto21/ftxui/module.p21` first
- confirm that `.p21/build/module_native.dylib` or `.p21/build/module_native.so` exists
- if you are testing the module locally, use the files under `tests/` and the local package path `p21.npinto21.ftxui`

If the module loads but runtime calls fail:
- check that the dynamic library exports the module registry and runtime hook symbols
- check that the internal package name used by the Pinto21 wrapper matches the package name returned by the registry hook

## Before The First Push

Before pushing this module to GitHub:
- keep `.p21/` ignored
- keep build outputs ignored
- decide whether `vendor/FTXUI` stays out of the repo
- make sure the local module tests pass
- make sure the README reflects the local workflow first

Only after that should this folder be turned into the standalone repository:
- `npinto21/ftxui`

## Current Scope

The current bridge already supports real FTXUI `screen + dom` rendering. The next likely expansion is interactive `component` support on top of `ScreenInteractive()`.
