# Examples

## Bind a document model

Both settings examples compile as complete programs. They create a GUI context, submit a neutral settings window, and verify a rendered frame without a graphics backend. Move their draw function into the host update loop to display it.

| Language | Complete source | Run from project root |
|---|---|---|
| C++ | [settings.cpp](examples/settings.cpp) | Configure with UMBER_CHECKS=ON, build, then run `ctest --test-dir build -R umber_settings` |
| Rust | [settings.rs](rust/examples/settings.rs) | `cargo run --manifest-path rust/Cargo.toml --example settings --locked` |

The model owns snapping, spacing and units. The library mutates those fields on interaction. The caller supplies the save callback. Use this same pattern for a model stored in a document, preferences service or undoable command layer.

## Compose a responsive inspector

In C++ pass one callback per column. In Rust match the indexed column callback. Each column has its own layout scope, so a tall panel in the left column can sit beside two shorter panels on the right. The same declarations stack when the viewport narrows.

~~~cpp
void inspector(umber::Ui& ui, bool& visible, umber::Curve& response) {
    ui.columns("inspector", {
        [&] { ui.section("Display", [&] { ui.toggle("Visible", visible); }); },
        [&] { ui.section("Envelope", [&] { ui.curve("Response", response); }); }
    });
}
~~~

~~~rust
use umber_ui::{egui, Kit};

fn inspector(k: &Kit, ui: &mut egui::Ui, visible: &mut bool, response: &mut [f32; 4]) {
    k.columns(ui, "inspector", 2, |ui, i| match i {
        0 => k.section(ui, "Display", |ui| { k.toggle(ui, "Visible", visible); }),
        _ => k.section(ui, "Envelope", |ui| { k.curve(ui, "Response", response); }),
    });
}
~~~

## Extend by composition

~~~rust
use umber_ui::{egui, Kit};

fn bounded_interval(k: &Kit, ui: &mut egui::Ui, id: &str, values: &mut [f32; 2]) -> bool {
    k.custom(ui, id, |ui| {
        let [low, high] = values;
        k.range(ui, "Interval", low, high, 0.0..=1.0).changed()
    })
}
~~~

~~~cpp
bool bounded_interval(umber::Ui& ui, const char* id, std::array<float, 2>& values) {
    bool changed = false;
    ui.custom(id, [&] { changed = ui.range("Interval", values[0], values[1], 0, 1); });
    return changed;
}
~~~

## Explore the galleries

Launch either standalone executable as described in INTEGRATION.md.

- Motion includes the three rail variants, a four-point envelope, sampled signal, an editable multistop ramp, enabled controls and a disabled checkbox. Drag an envelope knot or a slider thumb to compare the two renderers.
- Fields includes text, multiline and numeric input, shortcut capture, radio selection, searchable and multi-select dropdowns, a color picker and a filtered list.
- Layout includes icon tabs, subtabs, scoped nesting, grid cells, scroll regions, a collapsible section, a vertically resizable shelf, a table and progress.
- Overlays includes an anchored popup, a modal, context menus, tooltip, notification, floating palette, draggable notes, a composed control and live theme editing. Hover, press and hold, or tab through the controls to inspect live interaction states.

## Add a sidebar and a status action

In a C++ surface callback, compose navigation around any existing panel body. Keep page and search_open in your model.

~~~cpp
ui.accent_strip();
ui.header("Workspace", "");
ui.sidebar("pages", {{"Display", umber::icons::controls}, {"Layout", umber::icons::grid}},
          page, [&] { if (page == 0) draw_display(); else draw_layout(); });
if (ui.status_bar("Ready", "", true)) search_open = true;
~~~

The Rust sidebar passes the current selection to the content callback. Use this inside a Kit::workspace callback.

~~~rust
k.accent_strip(ui, None);
k.header(ui, "Workspace", "", |_| {});
k.sidebar(ui, "pages",
    &[("Display", umber_ui::icons::CONTROLS), ("Layout", umber_ui::icons::GRID)],
    &mut page, None, true, |ui, selected| {
        if selected == 0 { draw_display(ui); } else { draw_layout(ui); }
    });
if k.status_bar(ui, "Ready", "", true) { search_open = true; }
~~~
