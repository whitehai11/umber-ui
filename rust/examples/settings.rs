use umber_ui::{egui, Kit};
struct Settings {
    snapping: bool,
    spacing: f32,
    units: usize,
}
fn draw(ctx: &egui::Context, kit: &Kit, state: &mut Settings, mut save: impl FnMut(&Settings)) {
    kit.window(ctx, "Document settings", egui::vec2(420., 290.), |ui| {
        kit.header(ui, "Document", "Settings", |_| {});
        kit.section(ui, "Canvas", |ui| {
            kit.checkbox(ui, "Snap to grid", &mut state.snapping);
            kit.slider(ui, "Spacing", &mut state.spacing, 1.0..=64.0);
            kit.dropdown(ui, "Units", &["Points", "Millimeters"], &mut state.units);
        });
        if kit.button(ui, "Save").clicked() {
            save(state);
        }
    });
}
fn main() {
    let ctx = egui::Context::default();
    let kit = Kit::default();
    kit.apply(&ctx);
    let mut state = Settings {
        snapping: true,
        spacing: 12.,
        units: 0,
    };
    let frame = ctx.run(Default::default(), |ctx| {
        draw(ctx, &kit, &mut state, |_| {})
    });
    assert!(!frame.shapes.is_empty());
}
