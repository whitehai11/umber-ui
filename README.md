# Umber UI

Two independent immediate-mode component libraries 


| Implementation | Core | Interactive gallery | Host dependency |
|---|---|---|---|
| Rust | `rust/` | `showcases/egui/` | egui 0.31.1 |
| C++17 | `cpp/` | `showcases/imgui/` | Dear ImGui 1.91.9b |




Code is distributed under the [MIT license](LICENSE). The included Open Sans fonts have their [own license](design/fonts/LICENSE).

## Composing a workspace

Load the bundled Open Sans fonts, apply the theme, and draw an accent strip, header, sidebar, and status bar in order. The sidebar accepts an application-owned selection and a content callback. Place full-width fields above responsive columns, then group controls inside titled sections. The two interactive galleries show this composition with a motion editor.

| Element | Dear ImGui | egui |
|---|---|---|
| Root with a pinned footer | `surface` | `workspace` |
| Gradient strip | `accent_strip(height)` | `accent_strip(ui, height)` |
| Icon rail and scrollable body | `sidebar(id, tabs, selected, body, width, glow)` | `sidebar(ui, id, tabs, selected, width, glow, body)` |
| Status and optional search | `status_bar(text, detail, search)` | `status_bar(ui, text, detail, search)` |
| Tool window with options | `floating(id, open, size, options, body)` | `floating_with(ctx, id, open, size, options, body)` |

The search action returns a click. The application decides what to search. Set the sidebar width in logical pixels or use the theme default. Set `nav_icon` to change the glyph size. Four bundled symbols cover motion, controls, grid, and layers. Use the constants in `icons` or pass a glyph supported by the loaded font. Ship the entire design/fonts directory when using the C++ font loader.

Floating options control the title bar, accent strip, automatic sizing, and background opacity. Give each window a stable ID to preserve its position across frames. Persistence between runs uses the host framework's settings storage.

[Component examples](EXAMPLES.md) · [Dear ImGui capture](design/captures/imgui.png) · [egui capture](design/captures/egui.png)

For a flush strip at the very top of the root window, call `accent_strip(-1, true)` in C++ or `window_accent(ui, None)` in Rust before the header. For an inset strip inside a layout, use the ordinary `accent_strip`. Set `initial_position` in the floating options to suggest a position the first time a window opens.
