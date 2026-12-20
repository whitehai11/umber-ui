pub mod icons {
    pub const MOTION: &str = "\u{e000}";
    pub const CONTROLS: &str = "\u{e001}";
    pub const GRID: &str = "\u{e002}";
    pub const LAYERS: &str = "\u{e003}";
}
pub use egui;
pub use theme::Theme;
mod editors;
mod inputs;
mod layout;
mod theme;
pub use editors::Stop;
use egui::*;
pub use inputs::{Rail, Shortcut};

#[derive(Clone, Copy)]
pub struct FloatingOptions {
    pub title_bar: bool,
    pub strip: bool,
    pub auto_size: bool,
    pub opacity: f32,
    pub initial_position: Option<Pos2>,
}
impl Default for FloatingOptions {
    fn default() -> Self {
        Self {
            title_bar: true,
            strip: false,
            auto_size: false,
            opacity: 1.,
            initial_position: None,
        }
    }
}

#[derive(Clone, Default)]
pub struct Kit {
    pub theme: Theme,
}
impl Kit {
    pub fn new(theme: Theme) -> Self {
        Self { theme }
    }
    pub fn fonts(ctx: &Context, regular: Vec<u8>, heading: Vec<u8>) {
        let mut f = FontDefinitions::default();
        for (name, data, family) in [
            ("umber-body", regular, FontFamily::Proportional),
            (
                "umber-heading",
                heading,
                FontFamily::Name("umber-heading".into()),
            ),
        ] {
            f.font_data
                .insert(name.into(), FontData::from_owned(data).into());
            f.families.entry(family).or_default().insert(0, name.into());
        }
        f.font_data.insert(
            "umber-symbols".into(),
            FontData::from_static(include_bytes!("../../design/fonts/UmberSymbols.ttf")).into(),
        );
        f.families
            .entry(FontFamily::Proportional)
            .or_default()
            .insert(1, "umber-symbols".into());
        ctx.set_fonts(f);
    }
    pub fn apply(&self, ctx: &Context) {
        let t = &self.theme;
        let mut s = (*ctx.style()).clone();
        s.visuals = Visuals::dark();
        s.spacing.item_spacing = vec2(t.gap, t.gap);
        s.spacing.window_margin = Margin::same(t.pad as i8);
        s.spacing.button_padding = vec2(t.gap, t.unit);
        s.spacing.interact_size.y = t.height;
        s.spacing.icon_width = t.icon;
        s.spacing.icon_spacing = t.gap;
        s.spacing.icon_width_inner = t.icon * 0.6;
        s.spacing.scroll.bar_width = t.scrollbar;
        s.spacing.scroll.floating = false;
        s.spacing.scroll.foreground_color = false;
        for (style, size) in [
            (TextStyle::Body, t.body),
            (TextStyle::Button, t.body),
            (TextStyle::Small, t.small),
            (TextStyle::Heading, t.title),
        ] {
            s.text_styles.insert(style, FontId::proportional(size));
        }
        s.animation_time = t.transition_ms / 1000.;
        let v = &mut s.visuals;
        v.window_fill = t.canvas;
        v.panel_fill = t.panel;
        v.extreme_bg_color = t.field;
        v.faint_bg_color = t.panel;
        v.window_stroke = Stroke::new(t.border, t.line);
        v.window_corner_radius = CornerRadius::same(t.panel_radius as u8);
        v.popup_shadow = epaint::Shadow::NONE;
        v.window_shadow = epaint::Shadow::NONE;
        v.selection.bg_fill = t.active;
        v.selection.stroke = Stroke::new(t.border, t.accent);
        for (state, bg) in [
            (&mut v.widgets.noninteractive, t.panel),
            (&mut v.widgets.inactive, t.field),
            (&mut v.widgets.hovered, t.hover),
            (&mut v.widgets.active, t.active),
            (&mut v.widgets.open, t.active),
        ] {
            state.bg_fill = bg;
            state.weak_bg_fill = bg;
            state.bg_stroke = Stroke::new(t.border, t.line);
            state.fg_stroke = Stroke::new(t.border, t.text);
            state.corner_radius = CornerRadius::same(t.radius as u8);
            state.expansion = 0.;
        }
        v.widgets.hovered.bg_stroke.color = t.muted;
        v.widgets.active.bg_stroke.color = t.accent;
        ctx.set_style(s);
    }
    pub fn animate(&self, ctx: &Context, id: Id, target: f32, ms: f32) -> f32 {
        ctx.animate_value_with_time(id, target, ms.max(0.) / 1000.)
    }
    pub fn mix(a: Color32, b: Color32, t: f32) -> Color32 {
        let a = a.to_array();
        let b = b.to_array();
        let c = std::array::from_fn::<_, 4, _>(|i| {
            egui::lerp(a[i] as f32..=b[i] as f32, t.clamp(0., 1.)).round() as u8
        });
        Color32::from_rgba_premultiplied(c[0], c[1], c[2], c[3])
    }
}
