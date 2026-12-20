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
    /// A finite viewport for pinned navigation and status rows.
    pub fn workspace(&self, ctx: &Context, body: impl FnOnce(&mut Ui)) {
        let t = &self.theme;
        CentralPanel::default()
            .frame(
                Frame::new()
                    .fill(t.canvas)
                    .corner_radius(t.panel_radius as u8)
                    .stroke(Stroke::new(t.border, t.line))
                    .inner_margin(t.pad as i8),
            )
            .show(ctx, body);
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
    pub fn accent_strip(&self, ui: &mut Ui, height: Option<f32>) {
        self.paint_strip(ui, height, false);
    }
    pub fn window_accent(&self, ui: &mut Ui, height: Option<f32>) {
        self.paint_strip(ui, height, true);
    }
    fn paint_strip(&self, ui: &mut Ui, height: Option<f32>, edge: bool) {
        let t = &self.theme;
        let h = height.unwrap_or(t.strip_height);
        if h <= 0. {
            return;
        }
        let r = if edge {
            let outer = ui.clip_rect();
            let top = outer.top();
            let r = Rect::from_min_size(outer.min, vec2(outer.width(), h));
            ui.add_space((top + h + t.unit - ui.cursor().top()).max(0.));
            r
        } else {
            ui.allocate_exact_size(vec2(ui.available_width(), h), Sense::hover())
                .0
        };
        let mut mesh = Mesh::default();
        // Sample the quarter circles at the two upper corners.
        let radius = t.panel_radius.min(h).min(r.width() / 2.);
        for i in 0..18 {
            let x = if i < 9 {
                r.left() + radius * i as f32 / 8.
            } else {
                r.right() - radius * (17 - i) as f32 / 8.
            };
            let f = (x - r.left()) / r.width();
            let dx = (radius - (x - r.left()).min(r.right() - x)).max(0.);
            let top = radius - (radius * radius - dx * dx).max(0.).sqrt();
            let color = Self::mix(t.accent_start, t.accent_end, f);
            mesh.colored_vertex(pos2(x, r.top() + top), color);
            mesh.colored_vertex(pos2(x, r.bottom()), color);
            if i > 0 {
                let n = i * 2;
                mesh.add_triangle(n - 2, n - 1, n);
                mesh.add_triangle(n, n - 1, n + 1);
            }
        }
        ui.painter().add(mesh);
    }
    pub fn sidebar(
        &self,
        ui: &mut Ui,
        id: &str,
        tabs: &[(&str, &str)],
        selected: &mut usize,
        width: Option<f32>,
        glow: bool,
        content: impl FnOnce(&mut Ui, usize),
    ) {
        let t = &self.theme;
        let w = width.unwrap_or(t.sidebar_width);
        let h = (ui.available_height() - t.height - t.gap).max(t.height);
        ui.push_id(id, |ui| {
            ui.horizontal_top(|ui| {
                ui.allocate_ui_with_layout(vec2(w, h), Layout::top_down(Align::Min), |ui| {
                    ui.painter().rect_filled(ui.max_rect(), 0, t.sidebar);
                    ScrollArea::vertical().id_salt("navigation").show(ui, |ui| {
                        for (i, (name, glyph)) in tabs.iter().enumerate() {
                            let (rect, r) = ui.allocate_exact_size(vec2(w, w), Sense::click());
                            if r.clicked() {
                                *selected = i;
                            }
                            let a = ui.ctx().animate_bool_with_time(
                                r.id,
                                *selected == i,
                                t.transition_ms / 1000.,
                            );
                            let p = ui.painter();
                            p.rect_filled(
                                rect,
                                0,
                                Self::mix(
                                    if r.hovered() { t.hover } else { t.sidebar },
                                    t.field,
                                    a,
                                ),
                            );
                            if glow && a > 0. {
                                for ring in 1..=8 {
                                    p.circle_filled(
                                        rect.center(),
                                        t.nav_icon * (0.30 + 0.07 * ring as f32),
                                        t.accent.gamma_multiply(0.012 * a),
                                    );
                                }
                            }
                            p.text(
                                rect.center(),
                                Align2::CENTER_CENTER,
                                *glyph,
                                FontId::proportional(t.nav_icon),
                                Self::mix(t.icon_idle, t.icon_active, a),
                            );
                            r.on_hover_text(*name);
                        }
                    });
                });
                ui.allocate_ui_with_layout(
                    vec2(ui.available_width(), h),
                    Layout::top_down(Align::Min),
                    |ui| {
                        ScrollArea::vertical()
                            .id_salt("content")
                            .max_height(h)
                            .auto_shrink([false, false])
                            .show(ui, |ui| content(ui, *selected));
                    },
                );
            })
        });
    }
    fn heading(&self, ui: &Ui, title: &str) -> RichText {
        let mut text = RichText::new(title).size(self.theme.title);
        if ui.ctx().fonts(|f| {
            f.families()
                .contains(&FontFamily::Name("umber-heading".into()))
        }) {
            text = text.family(FontFamily::Name("umber-heading".into()));
        }
        text
    }
    pub fn header(&self, ui: &mut Ui, title: &str, detail: &str, actions: impl FnOnce(&mut Ui)) {
        ui.horizontal_wrapped(|ui| {
            ui.label(self.heading(ui, title));
            self.muted(ui, detail);
            actions(ui);
        });
        self.separator(ui);
    }
    pub fn footer(&self, ui: &mut Ui, text: &str, detail: &str) {
        self.status_bar(ui, text, detail, false);
    }
    pub fn status_bar(&self, ui: &mut Ui, text: &str, detail: &str, search: bool) -> bool {
        self.separator(ui);
        let mut clicked = false;
        ui.horizontal(|ui| {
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
            if search {
                ui.with_layout(Layout::right_to_left(Align::Center), |ui| {
                    let t = &self.theme;
                    let (r, response) = ui.allocate_exact_size(Vec2::splat(t.icon), Sense::click());
                    let radius = t.icon * 0.28;
                    let center = r.min + Vec2::splat(radius * 1.35);
                    let stroke = Stroke::new(
                        t.border * 1.5,
                        if response.hovered() {
                            t.icon_active
                        } else {
                            t.icon_idle
                        },
                    );
                    ui.painter().circle_stroke(center, radius, stroke);
                    ui.painter().line_segment(
                        [
                            center + Vec2::splat(radius * 0.7),
                            center + Vec2::splat(radius * 1.7),
                        ],
                        stroke,
                    );
                    clicked = response.on_hover_text("Search").clicked();
                });
            }
        });
        clicked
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
            ui.vertical_centered(|ui| {
                ui.label(self.heading(ui, title));
            });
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
            .default_width(ui.available_width())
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
        self.floating_with(ctx, id, open, size, crate::FloatingOptions::default(), body);
    }
    pub fn floating_with(
        &self,
        ctx: &Context,
        id: &str,
        open: &mut bool,
        size: Vec2,
        options: crate::FloatingOptions,
        body: impl FnOnce(&mut Ui),
    ) {
        let mut frame = Frame::window(&ctx.style());
        frame.fill = self
            .theme
            .canvas
            .gamma_multiply(options.opacity.clamp(0., 1.));
        let mut win = Window::new(id)
            .open(open)
            .title_bar(options.title_bar)
            .default_size(size)
            .frame(frame);
        if let Some(pos) = options.initial_position {
            win = win.default_pos(pos);
        }
        if options.auto_size {
            win = win.auto_sized();
        }
        win.show(ctx, |ui| {
            if options.strip {
                self.accent_strip(ui, None);
            }
            body(ui);
        });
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
