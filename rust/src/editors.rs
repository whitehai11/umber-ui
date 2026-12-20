use crate::{inputs::key_delta, Kit};
use egui::*;
use std::time::Duration;

#[derive(Clone, Copy, Debug)]
pub struct Stop {
    pub at: f32,
    pub color: Color32,
}
fn point(rect: Rect, x: f32, y: f32) -> Pos2 {
    pos2(
        rect.left() + rect.width() * x,
        rect.bottom() - rect.height() * y,
    )
}
fn spline(v: &[f32; 4], u: f32) -> f32 {
    let p = u * 3.;
    let i = (p as usize).min(2);
    let t = p - i as f32;
    let (a, b, c, d) = (v[i.saturating_sub(1)], v[i], v[i + 1], v[(i + 2).min(3)]);
    (0.5 * (2. * b
        + (-a + c) * t
        + (2. * a - 5. * b + 4. * c - d) * t * t
        + (-a + 3. * b - 3. * c + d) * t * t * t))
        .clamp(0., 1.)
}
impl Kit {
    fn canvas(&self, ui: &mut Ui, h: f32, grid: bool) -> (Rect, Response) {
        let t = &self.theme;
        let (rect, r) = ui.allocate_exact_size(
            vec2(ui.available_width().max(t.knob * 2. + 3.), h),
            Sense::click_and_drag(),
        );
        ui.painter().rect(
            rect,
            t.radius,
            t.canvas,
            Stroke::new(
                t.border,
                if r.has_focus() {
                    t.accent
                } else if r.hovered() {
                    t.muted
                } else {
                    t.line
                },
            ),
            StrokeKind::Inside,
        );
        let inner = rect.shrink(t.knob + t.border);
        if grid {
            for i in 1..4 {
                let x = i as f32 / 4.;
                ui.painter().line_segment(
                    [point(inner, x, 0.), point(inner, x, 1.)],
                    Stroke::new(t.border, t.grid),
                );
            }
            ui.painter().line_segment(
                [point(inner, 0., 0.5), point(inner, 1., 0.5)],
                Stroke::new(t.border, t.grid),
            );
        }
        (inner, r)
    }
    pub fn curve(&self, ui: &mut Ui, s: &str, v: &mut [f32; 4]) -> Response {
        ui.push_id(s, |ui| {
            ui.label(s);
            let (rect, mut r) = self.canvas(ui, self.theme.chart, true);
            let id = r.id.with("knot");
            let mut n = ui.data(|d| d.get_temp::<usize>(id).unwrap_or(1));
            let old = *v;
            if let Some(p) = r.interact_pointer_pos() {
                if ui.input(|i| i.pointer.any_pressed()) || r.clicked() {
                    r.request_focus();
                    n = (3. * (p.x - rect.left()) / rect.width())
                        .round()
                        .clamp(0., 3.) as usize;
                }
                v[n] = ((rect.bottom() - p.y) / rect.height()).clamp(0., 1.);
            }
            if r.has_focus() {
                n = (n as f32 + key_delta(ui, Key::ArrowLeft, Key::ArrowRight)).clamp(0., 3.)
                    as usize;
                v[n] = (v[n] + 0.01 * key_delta(ui, Key::ArrowDown, Key::ArrowUp)).clamp(0., 1.);
            }
            ui.data_mut(|d| d.insert_temp(id, n));
            ui.painter().add(Shape::line(
                (0..=80)
                    .map(|i| {
                        let x = i as f32 / 80.;
                        point(rect, x, spline(v, x))
                    })
                    .collect(),
                Stroke::new(self.theme.border * 1.6, self.theme.accent),
            ));
            for (i, y) in v.iter().enumerate() {
                ui.painter().circle_filled(
                    point(rect, i as f32 / 3., *y),
                    self.theme.knob,
                    if i == n && r.has_focus() {
                        self.theme.accent
                    } else {
                        self.theme.handle
                    },
                );
            }
            if old != *v {
                r.mark_changed();
            }
            r
        })
        .inner
    }
    pub fn gradient(&self, ui: &mut Ui, s: &str, stops: &mut Vec<Stop>) -> Response {
        ui.push_id(s, |ui| {
            ui.label(s);
            let (rect, mut r) = self.canvas(ui, self.theme.height, false);
            if stops.len() < 2 {
                *stops = vec![
                    Stop {
                        at: 0.,
                        color: self.theme.canvas,
                    },
                    Stop {
                        at: 1.,
                        color: self.theme.accent,
                    },
                ];
                r.mark_changed();
            }
            for stop in stops.iter_mut() {
                let at = if stop.at.is_finite() {
                    stop.at.clamp(0., 1.)
                } else {
                    0.
                };
                if at != stop.at {
                    stop.at = at;
                    r.mark_changed();
                }
            }
            if !stops.windows(2).all(|s| s[0].at <= s[1].at) {
                stops.sort_by(|a, b| a.at.total_cmp(&b.at));
                r.mark_changed();
            }
            if stops[0].at != 0. || stops.last().unwrap().at != 1. {
                stops[0].at = 0.;
                stops.last_mut().unwrap().at = 1.;
                r.mark_changed();
            }
            let id = r.id.with("stop");
            let mut n = ui
                .data(|d| d.get_temp::<usize>(id).unwrap_or(0))
                .min(stops.len() - 1);
            if let Some(p) = r.interact_pointer_pos() {
                let u = ((p.x - rect.left()) / rect.width()).clamp(0., 1.);
                if ui.input(|i| i.pointer.any_pressed()) || r.clicked() {
                    r.request_focus();
                    n = stops
                        .iter()
                        .enumerate()
                        .min_by(|(_, a), (_, b)| (a.at - u).abs().total_cmp(&(b.at - u).abs()))
                        .unwrap()
                        .0;
                }
                if n > 0 && n + 1 < stops.len() {
                    let x = u.clamp(stops[n - 1].at, stops[n + 1].at);
                    if stops[n].at != x {
                        stops[n].at = x;
                        r.mark_changed();
                    }
                }
            }
            if r.has_focus() {
                n = (n as f32 + key_delta(ui, Key::ArrowLeft, Key::ArrowRight))
                    .clamp(0., (stops.len() - 1) as f32) as usize;
            }
            let mut mesh = Mesh::default();
            for pair in stops.windows(2) {
                let i = mesh.vertices.len() as u32;
                for (s, y) in [
                    (&pair[0], 0.),
                    (&pair[0], 1.),
                    (&pair[1], 1.),
                    (&pair[1], 0.),
                ] {
                    mesh.colored_vertex(point(rect, s.at, y), s.color);
                }
                mesh.add_triangle(i, i + 1, i + 2);
                mesh.add_triangle(i, i + 2, i + 3);
            }
            ui.painter().add(mesh);
            for (i, s) in stops.iter().enumerate() {
                ui.painter().circle_filled(
                    point(rect, s.at, 0.),
                    self.theme.knob,
                    if i == n {
                        self.theme.handle
                    } else {
                        self.theme.muted
                    },
                );
            }
            ui.horizontal(|ui| {
                if self.color(ui, "Stop", &mut stops[n].color).changed() {
                    r.mark_changed();
                }
                if self.button(ui, "+").clicked() {
                    let j = n.min(stops.len() - 2);
                    let (a, b) = (stops[j], stops[j + 1]);
                    n = j + 1;
                    stops.insert(
                        n,
                        Stop {
                            at: (a.at + b.at) / 2.,
                            color: Self::mix(a.color, b.color, 0.5),
                        },
                    );
                    r.mark_changed();
                }
                self.disabled(ui, n == 0 || n + 1 == stops.len(), |ui| {
                    if self.button(ui, "−").clicked() {
                        stops.remove(n);
                        n -= 1;
                        r.mark_changed();
                    }
                });
            });
            if n > 0 && n + 1 < stops.len() {
                let bounds = stops[n - 1].at..=stops[n + 1].at;
                if self
                    .slider(ui, "Position", &mut stops[n].at, bounds)
                    .changed()
                {
                    r.mark_changed();
                }
            }
            ui.data_mut(|d| d.insert_temp(id, n));
            r
        })
        .inner
    }
    pub fn plot(&self, ui: &mut Ui, s: &str, values: &[f32]) {
        ui.push_id(s, |ui| {
            ui.label(s);
            let (rect, _) = self.canvas(ui, self.theme.chart, true);
            if values.len() > 1 {
                ui.painter().add(Shape::line(
                    values
                        .iter()
                        .enumerate()
                        .map(|(i, y)| {
                            point(rect, i as f32 / (values.len() - 1) as f32, y.clamp(0., 1.))
                        })
                        .collect(),
                    Stroke::new(self.theme.border * 1.6, self.theme.accent),
                ));
            }
        });
    }
    pub fn progress(&self, ui: &mut Ui, s: &str, f: f32) {
        ui.label(s);
        let value = self.animate(
            ui.ctx(),
            ui.id().with(s),
            f.clamp(0., 1.),
            self.theme.transition_ms,
        );
        let (rect, _) =
            ui.allocate_exact_size(vec2(ui.available_width(), self.theme.track), Sense::hover());
        ui.painter().rect_filled(rect, 0, self.theme.line);
        ui.painter().rect_filled(
            Rect::from_min_size(rect.min, vec2(rect.width() * value, rect.height())),
            0,
            self.theme.accent,
        );
    }
    pub fn table(&self, ui: &mut Ui, id: &str, headers: &[&str], rows: &[&[&str]]) {
        if headers.is_empty() {
            return;
        }
        ui.push_id(id, |ui| {
            let t = &self.theme;
            Frame::new()
                .fill(t.field)
                .inner_margin(t.unit as i8)
                .show(ui, |ui| {
                    ui.columns(headers.len(), |cols| {
                        for (col, title) in cols.iter_mut().zip(headers) {
                            col.label(*title);
                        }
                    });
                });
            for row in rows {
                self.separator(ui);
                ui.columns(headers.len(), |cols| {
                    for (i, col) in cols.iter_mut().enumerate() {
                        col.label(row.get(i).copied().unwrap_or(""));
                    }
                });
            }
        });
    }
    pub fn list_box(
        &self,
        ui: &mut Ui,
        s: &str,
        items: &[&str],
        n: &mut usize,
        height: f32,
    ) -> bool {
        let old = *n;
        ui.label(s);
        self.child(ui, s, height, |ui| {
            for (i, item) in items.iter().enumerate() {
                ui.selectable_value(n, i, *item);
            }
        });
        old != *n
    }
    pub fn context(&self, r: &Response, body: impl FnOnce(&mut Ui)) {
        r.context_menu(body);
    }
    pub fn tooltip(&self, r: Response, s: &str) -> Response {
        r.on_hover_text(s)
    }
    pub fn popup(
        &self,
        ui: &mut Ui,
        anchor: &Response,
        open: &mut bool,
        body: impl FnOnce(&mut Ui) -> bool,
    ) {
        let id = anchor.id.with("popup");
        let t = ui.ctx().animate_bool_with_time(
            id.with("fade"),
            *open,
            self.theme.transition_ms / 1000.,
        );
        if t == 0. {
            return;
        }
        let response = Area::new(id)
            .order(Order::Foreground)
            .fixed_pos(anchor.rect.left_bottom())
            .show(ui.ctx(), |ui| {
                Frame::popup(ui.style())
                    .show(ui, |ui| {
                        ui.set_opacity(t);
                        ui.add_enabled_ui(*open, body).inner
                    })
                    .inner
            });
        if response.inner
            || (!anchor.clicked() && response.response.clicked_elsewhere())
            || ui.input(|i| i.key_pressed(Key::Escape))
        {
            *open = false;
        }
    }
    pub fn modal(
        &self,
        ctx: &Context,
        id: &str,
        open: &mut bool,
        body: impl FnOnce(&mut Ui) -> bool,
    ) {
        let id = Id::new(id);
        let t =
            ctx.animate_bool_with_time(id.with("fade"), *open, self.theme.transition_ms / 1000.);
        if t == 0. {
            return;
        }
        let r = Modal::new(id).show(ctx, |ui| {
            ui.set_opacity(t);
            ui.add_enabled_ui(*open, body).inner
        });
        if r.inner || r.should_close() {
            *open = false;
        }
    }
    pub fn notify(&self, ctx: &Context, text: &str, seconds: f64) {
        let end = ctx.input(|i| i.time) + seconds;
        ctx.data_mut(|d| d.insert_temp(Id::new("umber.notice"), (text.to_owned(), end)));
        ctx.request_repaint();
    }
    pub fn notifications(&self, ctx: &Context) {
        let id = Id::new("umber.notice");
        if let Some((text, end)) = ctx.data(|d| d.get_temp::<(String, f64)>(id)) {
            let remaining = end - ctx.input(|i| i.time);
            if remaining <= 0. {
                ctx.data_mut(|d| d.remove::<(String, f64)>(id));
                return;
            }
            Area::new(id)
                .interactable(false)
                .order(Order::Tooltip)
                .anchor(Align2::RIGHT_BOTTOM, vec2(-self.theme.pad, -self.theme.pad))
                .show(ctx, |ui| {
                    Frame::popup(ui.style()).show(ui, |ui| {
                        ui.set_opacity(
                            (remaining as f32 * 1000. / self.theme.transition_ms.max(1.)).min(1.),
                        );
                        ui.label(text);
                    });
                });
            ctx.request_repaint_after(Duration::from_secs_f64(
                (remaining - self.theme.transition_ms as f64 / 1000.).max(0.),
            ));
        }
    }
}
