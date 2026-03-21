# p21@npinto21/ftxui@v1

`p21@npinto21/ftxui@v1` is a Pinto21 module that exposes a terminal UI API built on top of [FTXUI](https://github.com/ArthurSonzogni/FTXUI).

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

Current render model:
- `App()` and `ScreenInteractive()` both produce valid render targets for the current bridge
- `Render(target, node)` renders into the chosen target
- `Loop(target)` prints the most recently rendered frame
- for clarity, prefer using the same target for both `Render(...)` and `Loop(...)`

## Normal Usage

In a Pinto21 program, use the module like this:

```p21
package p21

use p21@npinto21/ftxui@v1

@"Module=%ftxui.Version, upstream=%ftxui.Upstream"\

screen := ftxui.ScreenInteractive()
txt := ftxui.Text("Hello from FTXUI")
ui := ftxui.Border(ftxui.VBox([txt]))

ftxui.Render(screen, ui)
ftxui.Loop(screen)
```

Then run:

```sh
pinto21-mod tidy app.p21
pinto21 app.p21
```

If you are using the Pinto21 binaries directly from the workspace instead of from an installed toolchain:

```sh
./build/bin/pinto21-mod tidy app.p21
./build/bin/pinto21 app.p21
```

Typical flow:
1. Create the script.
2. Run `pinto21-mod tidy <script.p21>`.
3. Run `pinto21 <script.p21>`.

That is the normal consumer flow. You do not need to run `make step-modtool` as part of normal module usage. That only exists for developing the Pinto21 toolchain itself.

## How Pinto21 Uses This Module

Pinto21 treats this as an external module, not as a core runtime native.

The high-level flow is:
1. `pinto21-mod tidy <script.p21>` scans `use p21@...` references.
2. Pinto21 updates `p21.mod` and `p21.lock`.
3. The module manifest `module.p21` is used to prepare the native build.
4. Pinto21 prepares `.p21/build` and `.p21/upstreams` for the module.
5. Pinto21 resolves the upstream declared in `module.p21`.
6. The native bridge and required upstream C++ sources are compiled into:
   `.p21/build/module_native.dylib` on macOS
   `.p21/build/module_native.so` on Linux
7. During semantic analysis and runtime execution, Pinto21 loads that dynamic library with the module-native loader.
8. The loader asks the module for its registry and runtime hooks, then resolves internal packages like `ftxui_native`.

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

That separation matters because a module extends the runtime, but it does not redefine the language frontend.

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
  Optional local development fallback.

## Local Development

This repository can also be developed directly inside a Pinto21 workspace.

In that case:
- the module source lives in this folder
- the module tests also live in this folder
- the host Pinto21 parser, semantic phase, interpreter, and module tooling are used to validate it

To prepare the native part locally from the Pinto21 workspace root:

```sh
make step-modtool
make modprepare-module MODULE_MANIFEST_FILE=modules/npinto21/ftxui/module.p21
```

## Module Tests

Tests for this module live inside this module directory.

Current module-owned test files:
- `tests/semantic/basic.p21`
- `tests/interpreter/basic.p21`

Those tests intentionally use the local package path:
- `use p21.npinto21.ftxui`

That allows the module to be validated from its own repository without requiring an external install step.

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

## Notes About `vendor/FTXUI`

For local workspace development, `vendor/FTXUI` is a practical fallback while the automatic upstream flow is still being finalized.

For the standalone Git repository, the preferred model is:
- keep `module.p21`
- keep the Pinto21 package files
- keep the native bridge files
- keep module-owned tests
- let Pinto21 prepare the upstream dependency into `.p21/upstreams`

That means `vendor/FTXUI` should usually stay out of the final repository unless you intentionally want a vendored distribution model.

## Troubleshooting

If `pinto21-mod tidy` fails with an upstream download error:
- check network access
- check that the upstream repository and version in `module.p21` are correct
- if you are working locally in a Pinto21 workspace, confirm that `vendor/FTXUI` exists

If the build fails with missing headers:
- check the `build include ...` entries in `module.p21`
- check that `.p21/upstreams/github/ArthurSonzogni/FTXUI/v6.1.9` was prepared correctly

If the build fails at link time:
- check the `build source ...` and `build glob ...` entries in `module.p21`
- make sure the bridge and all required upstream source files are included

If the semantic phase says a module-native package is invalid:
- confirm that the module was prepared successfully
- confirm that `.p21/build/module_native.dylib` or `.p21/build/module_native.so` exists
- if you are testing the module locally, use the files under `tests/` and the local package path `p21.npinto21.ftxui`

If the module loads but runtime calls fail:
- check that the dynamic library exports the module registry and runtime hook symbols
- check that the internal package name used by the Pinto21 wrapper matches the package name returned by the registry hook

If rendering finishes immediately:
- the current `Loop()` implementation prints a rendered frame once; it is not yet a full interactive event loop
- prefer `screen := ftxui.ScreenInteractive()` followed by `ftxui.Render(screen, ui)` and `ftxui.Loop(screen)`

## Current Scope

The current bridge already supports real FTXUI `screen + dom` rendering. The next likely expansion is interactive `component` support on top of `ScreenInteractive()`.
