# p21@npinto21/ftxui@v1

`p21@npinto21/ftxui@v1` is a Pinto21 module that exposes a terminal UI API built on top of [FTXUI](https://github.com/ArthurSonzogni/FTXUI).

The current bridge targets FTXUI `v6.1.9`.

## Host integration context

Inside the Pinto21 workspace, the host-side module infrastructure now lives in:

- `src/modules/manifest.*`
- `src/modules/package_resolver.*`
- `src/modules/native/module_native_*`
- `src/modules/native/core_native_packages.*`
- `src/cli/mod_main.c`

This module is loaded by that host infrastructure. The module itself owns the package API, bridge code, and native runtime hooks under `native/`.

## What This Module Provides

Public package:
- `p21.npinto21.ftxui`

Current public API:
- `App()`
- `ScreenInteractive()`
- `Text(value)`
- `DynamicText(value)`
- `VBox(items)`
- `HBox(items)`
- `Button(label)`
- `Input(value)`
- `Checkbox(label, checked)`
- `Menu(items, selected)`
- `ContainerVertical(items)`
- `ContainerHorizontal(items)`
- `ButtonPressCount(node)`
- `ButtonWasPressed(node)`
- `InputValue(node)`
- `InputChanged(node)`
- `CheckboxChecked(node)`
- `CheckboxChanged(node)`
- `TextValue(node)`
- `SetText(node, value)`
- `Color(node, name)`
- `BgColor(node, name)`
- `Bold(node)`
- `OnClick(node, handler)`
- `OnChange(node, handler)`
- `OnEnter(node, handler)`
- `OnKey(node, key, handler)`
- `Event(node)`
- `WidgetKind(node)`
- `MenuSelected(node)`
- `MenuSelectedLabel(node)`
- `MenuChanged(node)`
- `HasError(err)`
- `ErrorKind(err)`
- `ErrorMessage(err)`
- `ErrorSource(err)`
- `Raise(err)`
- `Border(node)`
- `Render(app, node)`
- `Stop(app)`
- `Loop(app)`

Current public constants:
- `Version`
- `Upstream`

Current render model:
- `App()` and `ScreenInteractive()` both produce valid render targets for the current bridge
- `Text()`, `VBox()`, and `HBox()` are DOM-oriented building blocks
- `DynamicText()` is a mutable text node for simple state-driven rerendering
- `Color()`, `BgColor()`, and `Bold()` provide basic visual styling
- `Button()`, `Input()`, `Checkbox()`, `Menu()`, `ContainerVertical()`, and `ContainerHorizontal()` are component-oriented building blocks
- `Border()` and `Render()` accept both DOM nodes and interactive components
- `Loop(target)` starts a real `ScreenInteractive` loop when running in a real terminal
- `OnKey(target, key, handler)` binds global hotkeys on a screen target
- in non-interactive environments, `Loop(target)` falls back to printing the most recently rendered frame once
- for clarity, prefer using the same target for both `Render(...)` and `Loop(...)`
- `Input()` is configured as single-line input in the current bridge

## Normal Usage

In a Pinto21 program, use the module like this:

```p21
package p21

use p21@npinto21/ftxui@v1

@"Module=%ftxui.Version, upstream=%ftxui.Upstream"\

screen := ftxui.ScreenInteractive()
search_input := ftxui.Input("Search module")
status_text := ftxui.DynamicText("Status: idle")
result_text := ftxui.DynamicText("Result: waiting for submit")
log_text := ftxui.DynamicText("Type in the input, then press Enter")

func onInput(evt: obj) {
    ftxui.SetText(status_text, "Status: typing")
    ftxui.SetText(log_text, evt.value)
}

func onSearch(evt: obj) {
    query := ftxui.InputValue(search_input)
    if (query == "") {
        ftxui.SetText(status_text, "Status: empty query")
        ftxui.SetText(result_text, "Result: nothing to process")
        ftxui.SetText(log_text, "Search submitted with an empty query")
    } else {
        ftxui.SetText(status_text, "Status: processing")
        ftxui.SetText(result_text, query)
        ftxui.SetText(log_text, "Search submitted")
    }
}

search_input = ftxui.OnChange(search_input, onInput)
search_input = ftxui.OnEnter(search_input, onSearch)

ui := ftxui.Border(ftxui.ContainerVertical([
    ftxui.Text("Pinto21 FTXUI callback demo"),
    ftxui.Text(""),
    search_input,
    ftxui.Text(""),
    status_text,
    result_text,
    log_text,
    ftxui.Text(""),
    ftxui.Text("Press Enter in the input to submit"),
    ftxui.Text("Press q or Esc to exit")
]))

ftxui.Render(screen, ui)
ftxui.Loop(screen)

@"search.value=%1", ftxui.InputValue(search_input)\
@"status=%1", ftxui.TextValue(status_text)\
@"result=%1", ftxui.TextValue(result_text)\
@"log=%1", ftxui.TextValue(log_text)\
```

Current event model:
- callbacks can run while the `ScreenInteractive` loop is active
- `OnChange(...)` is useful for live input updates
- `OnEnter(...)` is the recommended submit mechanism for single-line input flows
- `OnClick(...)` is available for buttons
- `OnKey(...)` is available for screen-level hotkeys such as `f1`, `f2`, `f3`, and `esc`
- after `Loop(screen)` you can still inspect widget state directly
- `Event(node)` returns a small event object such as `{ type: "click", ... }`, `{ type: "change", ... }`, or `{ type: "none" }`
- `DynamicText(...)` plus `SetText(...)` is the simplest way to reflect callback-driven state changes back into the UI

Current runtime/native error model:
- runtime and native failures now use a structured error object instead of an untyped error value
- current stable fields are:
  - `kind`
  - `message`
  - `source`
- the wrapper exposes:
  - `HasError(err)`
  - `ErrorKind(err)`
  - `ErrorMessage(err)`
  - `ErrorSource(err)`
  - `Raise(err)`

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
7. During semantic analysis and runtime execution, Pinto21 loads that dynamic library with the module-native loader in `src/modules/native/`.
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
- when Pinto21 is run in a non-interactive environment, `Loop()` falls back to a one-shot frame output
- in a real terminal, prefer `screen := ftxui.ScreenInteractive()` followed by `ftxui.Render(screen, ui)` and `ftxui.Loop(screen)`

Current interactive behavior:
- `Loop()` runs an interactive FTXUI loop in a real terminal
- press `q` or `Esc` to exit the current screen
- use `Enter` inside a single-line `Input()` to trigger `OnEnter(...)`
- use `OnKey(screen, "f1", ...)`, `OnKey(screen, "f2", ...)`, etc. for global hotkeys

## Current Scope

The current bridge already supports real FTXUI `screen + dom` rendering plus a first interactive component layer with:
- `Button`
- `Input`
- `Checkbox`
- `Menu`
- `ContainerVertical`
- `ContainerHorizontal`
- callbacks through `OnClick`, `OnChange`, `OnEnter`, and `OnKey`
- basic styling through `Color`, `BgColor`, and `Bold`
- state-driven text updates through `DynamicText` and `SetText`

The next likely expansion is improving focus and navigation between interactive components and making button-driven flows as smooth as the input submit path.
