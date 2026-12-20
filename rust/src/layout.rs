use crate::Kit;
use egui::*;
impl Kit {
    pub fn surface(&self, ctx: &Context, body: impl FnOnce(&mut Ui)) {
        let f = Frame::new()
            .fill(self.theme.canvas)
            .inner_margin(self.theme.pad as i8);
        CentralPanel::default().frame(f).show(ctx, |ui| {
            ScrollArea::vertical()
                .auto_shrink([false, false])
                .show(ui, body)
        });
    }
    pub fn window(&self, ctx: &Context, id: &str, size: Vec2, body: impl FnOnce(&mut Ui)) {
        Window::new(id)
            .title_bar(false)
            .min_width(self.theme.column_min)
            .default_size(size)
            .vscroll(true)
            .show(ctx, body);
    }
    pub fn label(&self, ui: &mut Ui, s: &str) -> Response {
        ui.label(s)
    }
    pub fn muted(&self, ui: &mut Ui, s: &str) -> Response {
        ui.colored_label(self.theme.muted, s)
    }
    pub fn separator(&self, ui: &mut Ui) {
        ui.add(Separator::default().spacing(self.theme.border));
    }
    pub fn spacer(&self, ui: &mut Ui, h: f32) {
        ui.add_space(h);
    }
    pub fn header(&self, ui: &mut Ui, title: &str, detail: &str, actions: impl FnOnce(&mut Ui)) {
        ui.horizontal_wrapped(|ui| {
            let mut text = RichText::new(title).size(self.theme.title);
            if ui.ctx().fonts(|f| {
                f.families()
                    .contains(&FontFamily::Name("umber-heading".into()))
            }) {
                text = text.family(FontFamily::Name("umber-heading".into()));
            }
            ui.label(text);
            self.muted(ui, detail);
            actions(ui);
        });
        self.separator(ui);
    }
    pub fn footer(&self, ui: &mut Ui, text: &str, detail: &str) {
        self.separator(ui);
        ui.horizontal_wrapped(|ui| {
            ui.label(
                RichText::new(text)
                    .size(self.theme.small)
                    .color(self.theme.muted),
            );
            ui.label(
                RichText::new(detail)
                    .size(self.theme.small)
                    .color(self.theme.muted),
            );
        });
    }
    pub fn panel(&self, ui: &mut Ui, id: &str, body: impl FnOnce(&mut Ui)) {
        let t = &self.theme;
        ui.push_id(id, |ui| {
            Frame::new()
                .fill(t.panel)
                .inner_margin(t.pad as i8)
                .corner_radius(t.panel_radius as u8)
                .stroke(Stroke::new(t.border, t.line))
                .show(ui, |ui| {
                    ui.set_min_width(ui.available_width());
                    ui.with_layout(Layout::top_down(Align::Min), body);
                });
        });
    }
    pub fn section(&self, ui: &mut Ui, title: &str, body: impl FnOnce(&mut Ui)) {
        self.panel(ui, title, |ui| {
            self.muted(ui, title);
            self.separator(ui);
            body(ui);
        });
    }
    pub fn group(&self, ui: &mut Ui, id: &str, body: impl FnOnce(&mut Ui)) {
        ui.push_id(id, body);
    }
    pub fn custom<R>(&self, ui: &mut Ui, id: &str, body: impl FnOnce(&mut Ui) -> R) -> R {
        ui.push_id(id, body).inner
    }
    pub fn horizontal(&self, ui: &mut Ui, id: &str, body: impl FnOnce(&mut Ui)) {
        ui.push_id(id, |ui| ui.horizontal_wrapped(body));
    }
    pub fn vertical(&self, ui: &mut Ui, id: &str, body: impl FnOnce(&mut Ui)) {
        ui.push_id(id, |ui| ui.vertical(body));
    }
    pub fn grid(
        &self,
        ui: &mut Ui,
        id: &str,
        columns: usize,
        cells: usize,
        mut body: impl FnMut(&mut Ui, usize),
    ) {
        let cols = columns.max(1).min(cells.max(1));
        ui.push_id(id, |ui| {
            for start in (0..cells).step_by(cols) {
                ui.columns(cols, |col| {
                    for (offset, slot) in col.iter_mut().take(cells - start).enumerate() {
                        slot.push_id(start + offset, |ui| body(ui, start + offset));
                    }
                });
            }
        });
    }
    pub fn columns(&self, ui: &mut Ui, id: &str, count: usize, body: impl FnMut(&mut Ui, usize)) {
        let fit = ((ui.available_width() + self.theme.gap)
            / (self.theme.column_min + self.theme.gap)) as usize;
        self.grid(ui, id, fit, count, body);
    }
    pub fn child(&self, ui: &mut Ui, id: &str, height: f32, body: impl FnOnce(&mut Ui)) {
        self.panel(ui, id, |ui| self.scroll(ui, "contents", height, body));
    }
    pub fn scroll(&self, ui: &mut Ui, id: &str, height: f32, body: impl FnOnce(&mut Ui)) {
        ScrollArea::vertical()
            .id_salt(id)
            .max_height(height)
            .auto_shrink([false, false])
            .show(ui, body);
    }
    pub fn resizable(&self, ui: &mut Ui, id: &str, height: f32, body: impl FnOnce(&mut Ui)) {
        Resize::default()
            .id_salt(id)
            .resizable([false, true])
            .default_height(height)
            .show(ui, |ui| {
                self.scroll(ui, "scroll", ui.available_height(), body)
            });
    }
    pub fn collapsible(
        &self,
        ui: &mut Ui,
        title: &str,
        open: &mut bool,
        body: impl FnOnce(&mut Ui),
    ) {
        ui.push_id(title, |ui| {
            if self.button(ui, title).clicked() {
                *open = !*open;
            }
            let amount = ui.ctx().animate_bool_with_time(
                ui.id().with("open"),
                *open,
                self.theme.transition_ms / 1000.,
            );
            let mut state = egui::collapsing_header::CollapsingState::load_with_default_open(
                ui.ctx(),
                ui.id().with("body"),
                *open,
            );
            state.set_open(*open);
            state.show_body_unindented(ui, |ui| {
                ui.set_opacity(amount);
                body(ui);
            });
        });
    }
    pub fn disabled(&self, ui: &mut Ui, disabled: bool, body: impl FnOnce(&mut Ui)) {
        ui.add_enabled_ui(!disabled, |ui| {
            if disabled {
                ui.set_opacity(self.theme.disabled_opacity);
            }
            body(ui);
        });
    }
    pub fn nav_group(&self, ui: &mut Ui, title: &str, body: impl FnOnce(&mut Ui)) {
        ui.push_id(title, |ui| {
            self.muted(ui, title);
            body(ui);
        });
    }
    fn tab_row(
        &self,
        ui: &mut Ui,
        id: &str,
        items: &[(&str, &str)],
        selected: &mut usize,
        line: bool,
    ) -> bool {
        let old = *selected;
        self.horizontal(ui, id, |ui| {
            ui.spacing_mut().item_spacing.x = self.theme.unit;
            for (i, (s, icon)) in items.iter().enumerate() {
                let n = ui.id().with(i);
                let a = ui.ctx().animate_bool_with_time(
                    n,
                    *selected == i,
                    self.theme.transition_ms / 1000.,
                );
                let r = ui.add(
                    Button::new(if icon.is_empty() { *s } else { *icon }).fill(Self::mix(
                        self.theme.canvas,
                        self.theme.active,
                        a,
                    )),
                );
                if line && a > 0. {
                    ui.painter().line_segment(
                        [r.rect.left_bottom(), r.rect.right_bottom()],
                        Stroke::new(
                            self.theme.border,
                            Self::mix(self.theme.line, self.theme.accent, a),
                        ),
                    );
                }
                if r.clicked() {
                    *selected = i;
                }
                if !icon.is_empty() {
                    r.on_hover_text(*s);
                }
            }
        });
        old != *selected
    }
    pub fn icon_tabs(&self, ui: &mut Ui, id: &str, items: &[(&str, &str)], n: &mut usize) -> bool {
        self.tab_row(ui, id, items, n, true)
    }
    pub fn tabs(&self, ui: &mut Ui, id: &str, items: &[&str], n: &mut usize) -> bool {
        self.tab_row(
            ui,
            id,
            &items.iter().map(|s| (*s, "")).collect::<Vec<_>>(),
            n,
            true,
        )
    }
    pub fn subtabs(&self, ui: &mut Ui, id: &str, items: &[&str], n: &mut usize) -> bool {
        self.segmented(ui, id, items, n)
    }
    pub fn segmented(&self, ui: &mut Ui, id: &str, items: &[&str], n: &mut usize) -> bool {
        self.tab_row(
            ui,
            id,
            &items.iter().map(|s| (*s, "")).collect::<Vec<_>>(),
            n,
            false,
        )
    }
    pub fn floating(
        &self,
        ctx: &Context,
        id: &str,
        open: &mut bool,
        size: Vec2,
        body: impl FnOnce(&mut Ui),
    ) {
        Window::new(id)
            .open(open)
            .default_size(size)
            .show(ctx, body);
    }
    pub fn draggable(
        &self,
        ctx: &Context,
        id: &str,
        open: &mut bool,
        size: Vec2,
        body: impl FnOnce(&mut Ui),
    ) {
        self.floating(ctx, id, open, size, body);
    }
}
