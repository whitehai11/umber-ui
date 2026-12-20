use crate::{Kit, Theme};
use egui::*;
use std::ops::RangeInclusive;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Shortcut {
    pub modifiers: Modifiers,
    pub key: Key,
}

pub struct Rail<'a> {
    pub theme: &'a Theme,
    pub value: &'a mut f32,
    pub upper: Option<&'a mut f32>,
    pub bounds: RangeInclusive<f32>,
    pub integral: bool,
}
struct NumericRail<'a> {
    theme: &'a Theme,
    value: &'a mut f64,
    upper: Option<&'a mut f64>,
    bounds: RangeInclusive<f64>,
    integral: bool,
}
impl Widget for Rail<'_> {
    fn ui(mut self, ui: &mut Ui) -> Response {
        let mut low = *self.value as f64;
        let mut high = self.upper.as_deref().map(|v| *v as f64);
        let response = ui.add(NumericRail {
            theme: self.theme,
            value: &mut low,
            upper: high.as_mut(),
            bounds: *self.bounds.start() as f64..=*self.bounds.end() as f64,
            integral: self.integral,
        });
        *self.value = low as f32;
        if let (Some(out), Some(v)) = (self.upper.as_deref_mut(), high) {
            *out = v as f32;
        }
        response
    }
}
impl Widget for NumericRail<'_> {
    fn ui(mut self, ui: &mut Ui) -> Response {
        let t = self.theme;
        let (rect, mut r) = ui.allocate_exact_size(
            vec2(ui.available_width().max(t.knob * 2. + 1.), t.icon),
            Sense::click_and_drag(),
        );
        let left = rect.left() + t.knob;
        let span = rect.width() - 2. * t.knob;
        let (min, max) = (*self.bounds.start(), *self.bounds.end());
        let diff = max - min;
        let x = |v: f64| {
            left + span
                * if diff > 0. {
                    ((v - min) / diff).clamp(0., 1.) as f32
                } else {
                    0.
                }
        };
        let id = r.id.with("upper");
        let mut hi = self.upper.is_some() && ui.data(|d| d.get_temp::<bool>(id).unwrap_or(false));
        if let Some(mouse) = r.interact_pointer_pos() {
            if ui.input(|i| i.pointer.any_pressed()) || r.clicked() {
                r.request_focus();
                if let Some(v) = self.upper.as_deref() {
                    hi = (x(*v) - mouse.x).abs() < (x(*self.value) - mouse.x).abs();
                }
            }
        }
        if self.upper.is_some()
            && r.has_focus()
            && ui.input_mut(|i| i.consume_key(Modifiers::NONE, Key::Space))
        {
            hi = !hi;
        }
        ui.data_mut(|d| d.insert_temp(id, hi));
        let high = self.upper.as_deref().copied();
        let low = *self.value;
        let f = if hi {
            self.upper.as_deref_mut().unwrap()
        } else {
            &mut *self.value
        };
        let old = *f;
        if diff > 0. {
            if r.is_pointer_button_down_on() || r.dragged() || r.clicked() {
                if let Some(p) = r.interact_pointer_pos() {
                    *f = min + diff * ((p.x - left) / span).clamp(0., 1.) as f64;
                }
            }
            if r.has_focus() {
                let step = if self.integral { 1. } else { diff / 100. };
                *f += step * key_delta(ui, Key::ArrowLeft, Key::ArrowRight) as f64;
            }
            if self.integral {
                *f = f.round();
            }
            *f = f.clamp(
                if hi { low } else { min },
                if hi { max } else { high.unwrap_or(max) },
            );
        }
        if *f != old {
            r.mark_changed();
        }
        let y = rect.center().y;
        let p = ui.painter();
        p.line_segment(
            [pos2(left, y), pos2(left + span, y)],
            Stroke::new(t.track, t.grid),
        );
        let lo = x(*self.value);
        let end = self.upper.as_deref().map(|v| x(*v)).unwrap_or(lo);
        let start = if self.upper.is_some() { lo } else { left };
        if end > start {
            let mut mesh = Mesh::default();
            let radius = t.track / 2.;
            for (x, color) in [(start, t.accent_start), (end, t.accent_end)] {
                mesh.colored_vertex(pos2(x, y - radius), color);
                mesh.colored_vertex(pos2(x, y + radius), color);
            }
            mesh.add_triangle(0, 1, 2);
            mesh.add_triangle(2, 1, 3);
            p.circle_filled(pos2(start, y), radius, t.accent_start);
            p.circle_filled(pos2(end, y), radius, t.accent_end);
            p.add(mesh);
        }
        let a = ui.ctx().animate_bool_with_time(
            r.id.with("active"),
            r.is_pointer_button_down_on(),
            t.active_ms / 1000.,
        );
        let knob = Kit::mix(t.handle, t.accent, a);
        if t.show_slider_handle || self.upper.is_some() || r.hovered() || r.dragged() {
            p.circle_filled(pos2(lo, y), t.knob, knob);
        }
        if self.upper.is_some() {
            p.circle_filled(pos2(end, y), t.knob, knob);
        }
        if r.has_focus() {
            p.rect_stroke(
                rect,
                t.radius,
                Stroke::new(t.border, t.accent),
                StrokeKind::Inside,
            );
        }
        r
    }
}
pub(crate) fn key_delta(ui: &Ui, minus: Key, plus: Key) -> f32 {
    ui.input_mut(|i| {
        (i.consume_key(Modifiers::NONE, plus) as i32 - i.consume_key(Modifiers::NONE, minus) as i32)
            as f32
    })
}
impl Kit {
    pub fn button(&self, ui: &mut Ui, s: &str) -> Response {
        let id = ui.next_auto_id();
        let old = ui.ctx().read_response(id);
        let hot = old.as_ref().is_some_and(|r| r.hovered());
        let active = old.is_some_and(|r| r.is_pointer_button_down_on());
        let h = ui
            .ctx()
            .animate_bool_with_time(id.with("hover"), hot, self.theme.hover_ms / 1000.);
        let a = ui.ctx().animate_bool_with_time(
            id.with("active"),
            active,
            self.theme.active_ms / 1000.,
        );
        ui.add(Button::new(s).fill(Self::mix(
            Self::mix(self.theme.field, self.theme.hover, h),
            self.theme.active,
            a,
        )))
    }
    pub fn icon_button(&self, ui: &mut Ui, id: &str, glyph: &str) -> Response {
        ui.push_id(id, |ui| {
            let t = &self.theme;
            let (rect, r) = ui.allocate_exact_size(Vec2::splat(t.height), Sense::click());
            let hot = ui
                .ctx()
                .animate_bool_with_time(r.id, r.hovered(), t.hover_ms / 1000.);
            let p = ui.painter();
            p.circle(
                rect.center(),
                t.height / 2. - t.border,
                Self::mix(t.panel, t.hover, hot),
                Stroke::new(t.border, if r.has_focus() { t.accent } else { t.line }),
            );
            p.text(
                rect.center(),
                Align2::CENTER_CENTER,
                glyph,
                FontId::proportional(t.body),
                t.muted,
            );
            r.on_hover_text(id)
        })
        .inner
    }
    pub fn checkbox(&self, ui: &mut Ui, s: &str, v: &mut bool) -> Response {
        let t = &self.theme;
        ui.scope(|ui| {
            let on = ui.ctx().animate_bool_with_time(
                ui.next_auto_id().with("checked"),
                *v,
                t.active_ms / 1000.,
            );
            let widgets = &mut ui.visuals_mut().widgets;
            for state in [
                &mut widgets.inactive,
                &mut widgets.hovered,
                &mut widgets.active,
            ] {
                state.bg_fill = Self::mix(state.bg_fill, t.accent, on);
                state.fg_stroke = Stroke::new(t.border * 1.5, t.handle);
            }
            ui.checkbox(v, s)
        })
        .inner
    }
    pub fn toggle(&self, ui: &mut Ui, s: &str, v: &mut bool) -> Response {
        let t = &self.theme;
        let galley =
            ui.painter()
                .layout_no_wrap(s.to_owned(), FontId::proportional(t.body), t.text);
        let w = t.icon * 1.9;
        let (rect, mut r) =
            ui.allocate_exact_size(vec2(w + t.gap + galley.size().x, t.height), Sense::click());
        if r.clicked() {
            *v = !*v;
            r.mark_changed();
        }
        let a = ui
            .ctx()
            .animate_bool_with_time(r.id, *v, t.transition_ms / 1000.);
        let track =
            Rect::from_center_size(pos2(rect.left() + w / 2., rect.center().y), vec2(w, t.icon));
        ui.painter().rect_filled(
            track,
            t.icon / 2.,
            Self::mix(if r.hovered() { t.hover } else { t.field }, t.accent, a),
        );
        ui.painter().circle_filled(
            pos2(
                track.left() + t.icon / 2. + (w - t.icon) * a,
                track.center().y,
            ),
            t.icon / 2. - 2. * t.border,
            Self::mix(t.muted, t.canvas, a),
        );
        ui.painter().galley(
            pos2(
                track.right() + t.gap,
                rect.center().y - galley.size().y / 2.,
            ),
            galley,
            t.text,
        );
        if r.has_focus() {
            ui.painter().rect_stroke(
                rect,
                t.radius,
                Stroke::new(t.border, t.accent),
                StrokeKind::Inside,
            );
        }
        r
    }
    fn rail(
        &self,
        ui: &mut Ui,
        s: &str,
        v: &mut f32,
        upper: Option<&mut f32>,
        bounds: RangeInclusive<f32>,
        integral: bool,
    ) -> Response {
        ui.push_id(s, |ui| {
            ui.scope(|ui| {
                ui.spacing_mut().interact_size.y = 0.;
                ui.horizontal(|ui| {
                    ui.label(s);
                    ui.with_layout(Layout::right_to_left(Align::Center), |ui| {
                        self.muted(
                            ui,
                            &match upper.as_deref() {
                                Some(b) => format!("{v:.2} – {b:.2}"),
                                None if integral => format!("{v:.0}"),
                                None => format!("{v:.2}"),
                            },
                        );
                    });
                });
            });
            ui.add(Rail {
                theme: &self.theme,
                value: v,
                upper,
                bounds,
                integral,
            })
        })
        .inner
    }
    pub fn slider(&self, ui: &mut Ui, s: &str, v: &mut f32, b: RangeInclusive<f32>) -> Response {
        self.rail(ui, s, v, None, b, false)
    }
    pub fn slider_int(
        &self,
        ui: &mut Ui,
        s: &str,
        v: &mut i32,
        b: RangeInclusive<i32>,
    ) -> Response {
        let mut f = *v as f64;
        let response = ui
            .push_id(s, |ui| {
                ui.scope(|ui| {
                    ui.spacing_mut().interact_size.y = 0.;
                    ui.horizontal(|ui| {
                        ui.label(s);
                        ui.with_layout(Layout::right_to_left(Align::Center), |ui| {
                            self.muted(ui, &v.to_string())
                        });
                    });
                });
                ui.add(NumericRail {
                    theme: &self.theme,
                    value: &mut f,
                    upper: None,
                    bounds: *b.start() as f64..=*b.end() as f64,
                    integral: true,
                })
            })
            .inner;
        *v = f as i32;
        response
    }
    pub fn range(
        &self,
        ui: &mut Ui,
        s: &str,
        low: &mut f32,
        high: &mut f32,
        b: RangeInclusive<f32>,
    ) -> Response {
        self.rail(ui, s, low, Some(high), b, false)
    }
    pub fn radio(&self, ui: &mut Ui, s: &str, n: &mut usize, value: usize) -> Response {
        ui.radio_value(n, value, s)
    }
    pub fn input(&self, ui: &mut Ui, s: &str, v: &mut String) -> Response {
        ui.label(s);
        ui.add(
            TextEdit::singleline(v)
                .id_source(ui.id().with(s))
                .desired_width(f32::INFINITY),
        )
    }
    pub fn multiline(&self, ui: &mut Ui, s: &str, v: &mut String, h: f32) -> Response {
        ui.label(s);
        ui.add_sized(
            [ui.available_width(), h],
            TextEdit::multiline(v).id_source(ui.id().with(s)),
        )
    }
    pub fn number(&self, ui: &mut Ui, s: &str, v: &mut f32) -> Response {
        ui.label(s);
        ui.add_sized(
            vec2(ui.available_width(), self.theme.height),
            DragValue::new(v).fixed_decimals(3),
        )
    }
    pub fn search(&self, ui: &mut Ui, s: &str, v: &mut String) -> Response {
        ui.add(
            TextEdit::singleline(v)
                .id_source(ui.id().with(s))
                .hint_text(s)
                .desired_width(f32::INFINITY),
        )
    }
    pub fn color(&self, ui: &mut Ui, s: &str, c: &mut Color32) -> Response {
        ui.horizontal(|ui| {
            let r = ui.color_edit_button_srgba(c);
            ui.label(s);
            r
        })
        .inner
    }
    fn choice(
        &self,
        ui: &mut Ui,
        s: &str,
        preview: &str,
        mut options: impl FnMut(&mut Ui) -> (bool, bool),
    ) -> Response {
        let t = &self.theme;
        ui.label(s);
        let (rect, mut anchor) =
            ui.allocate_exact_size(vec2(ui.available_width(), t.height), Sense::click());
        let id = ui.id().with(s);
        let mut open = ui.data(|d| d.get_temp::<bool>(id).unwrap_or(false));
        if anchor.clicked() {
            open = !open;
        }
        let h =
            ui.ctx()
                .animate_bool_with_time(id.with("hover"), anchor.hovered(), t.hover_ms / 1000.);
        ui.painter().rect(
            rect,
            t.radius,
            Self::mix(t.field, t.hover, h),
            Stroke::new(t.border, if anchor.has_focus() { t.accent } else { t.line }),
            StrokeKind::Inside,
        );
        let clip = Rect::from_min_max(rect.min, pos2(rect.right() - t.height, rect.bottom()));
        ui.painter()
            .with_clip_rect(clip.intersect(ui.clip_rect()))
            .text(
                pos2(rect.left() + t.gap, rect.center().y),
                Align2::LEFT_CENTER,
                preview,
                FontId::proportional(t.body),
                t.text,
            );
        let c = pos2(rect.right() - t.pad, rect.center().y);
        let r = t.unit;
        ui.painter().add(Shape::line(
            vec![
                c + vec2(-r, -r / 2.),
                c + vec2(0., r / 2.),
                c + vec2(r, -r / 2.),
            ],
            Stroke::new(t.border, t.muted),
        ));
        let mut changed = false;
        self.popup(ui, &anchor, &mut open, |ui| {
            ui.set_width(
                (rect.width() - 2. * ui.style().spacing.menu_margin.leftf()).max(t.height),
            );
            ScrollArea::vertical()
                .max_height(t.chart * 2.)
                .show(ui, |ui| {
                    let (c, dismiss) = options(ui);
                    changed = c;
                    dismiss
                })
                .inner
        });
        ui.data_mut(|d| d.insert_temp(id, open));
        if changed {
            anchor.mark_changed();
        }
        anchor.widget_info(|| WidgetInfo::labeled(WidgetType::ComboBox, ui.is_enabled(), s));
        anchor
    }
    fn single_choice(
        &self,
        ui: &mut Ui,
        s: &str,
        items: &[&str],
        n: &mut usize,
        filter: bool,
    ) -> Response {
        let preview = items.get(*n).copied().unwrap_or("Select…");
        self.choice(ui, s, preview, |ui| {
            let id = ui.id().with("query");
            let mut query = ui.data(|d| d.get_temp::<String>(id).unwrap_or_default());
            if filter {
                self.search(ui, "Search…", &mut query);
                ui.data_mut(|d| d.insert_temp(id, query.clone()));
            }
            let q = query.to_lowercase();
            let mut result = (false, false);
            for (i, item) in items.iter().enumerate() {
                if (!filter || item.to_lowercase().contains(&q))
                    && ui.selectable_label(*n == i, *item).clicked()
                {
                    result = (*n != i, true);
                    *n = i;
                }
            }
            result
        })
    }
    pub fn dropdown(&self, ui: &mut Ui, s: &str, items: &[&str], n: &mut usize) -> Response {
        self.single_choice(ui, s, items, n, false)
    }
    pub fn searchable(&self, ui: &mut Ui, s: &str, items: &[&str], n: &mut usize) -> Response {
        self.single_choice(ui, s, items, n, true)
    }
    pub fn multi_select(
        &self,
        ui: &mut Ui,
        s: &str,
        items: &[&str],
        checks: &mut Vec<bool>,
    ) -> Response {
        checks.resize(items.len(), false);
        let preview = items
            .iter()
            .zip(checks.iter())
            .filter_map(|(s, v)| v.then_some(*s))
            .collect::<Vec<_>>()
            .join(", ");
        self.choice(
            ui,
            s,
            if preview.is_empty() {
                "Select…"
            } else {
                &preview
            },
            |ui| {
                let mut changed = false;
                for (s, v) in items.iter().zip(checks.iter_mut()) {
                    changed |= ui.checkbox(v, *s).changed();
                }
                (changed, false)
            },
        )
    }
    pub fn shortcut(&self, ui: &mut Ui, s: &str, chord: &mut Option<Shortcut>) -> Response {
        ui.label(s);
        let id = ui.id().with(s);
        let mut listen = ui.data(|d| d.get_temp::<bool>(id).unwrap_or(false));
        let text = if listen {
            "Press keys…".into()
        } else if let Some(c) = chord {
            ui.ctx()
                .format_shortcut(&KeyboardShortcut::new(c.modifiers, c.key))
        } else {
            "Unassigned".into()
        };
        let mut r = self.button(ui, &text);
        if r.clicked() {
            listen = !listen;
        } else if listen {
            if r.clicked_elsewhere() || !ui.is_enabled() {
                listen = false;
            } else {
                let captured = ui.input(|i| {
                    i.events.iter().find_map(|e| {
                        if let Event::Key {
                            key,
                            modifiers,
                            pressed: true,
                            repeat: false,
                            ..
                        } = e
                        {
                            Some((*key, *modifiers))
                        } else {
                            None
                        }
                    })
                });
                if let Some((key, modifiers)) = captured {
                    listen = false;
                    if key != Key::Escape {
                        let next = (key != Key::Backspace).then_some(Shortcut { key, modifiers });
                        if *chord != next {
                            *chord = next;
                            r.mark_changed();
                        }
                    }
                }
            }
        }
        ui.data_mut(|d| d.insert_temp(id, listen));
        r
    }
}
