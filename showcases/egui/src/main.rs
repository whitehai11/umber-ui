use std::{fs::File, io::BufWriter};
use umber_ui::{egui::*, Kit, Shortcut, Stop};
struct Gallery {
    k: Kit,
    finder: bool,
    page: usize,
    mode: usize,
    preset: usize,
    samples: i32,
    item: usize,
    sub: usize,
    nav: usize,
    radio: usize,
    enabled: bool,
    guides: bool,
    locked: bool,
    fold: bool,
    pop: bool,
    dialog: bool,
    palette: bool,
    panel: bool,
    duration: f32,
    low: f32,
    high: f32,
    number: f32,
    envelope: [f32; 4],
    ramp: Vec<Stop>,
    ink: Color32,
    name: String,
    notes: String,
    query: String,
    flags: Vec<bool>,
    key: Option<Shortcut>,
    frame: u32,
    capture: Option<String>,
}
const PRESETS: &[&str] = &["Soft rise", "Linear", "Ease out", "Step"];
impl Gallery {
    fn new(ctx: &Context) -> Self {
        let k = Kit::default();
        Kit::fonts(
            ctx,
            include_bytes!("../../../design/fonts/OpenSans-Regular.ttf").to_vec(),
            include_bytes!("../../../design/fonts/OpenSans-Semibold.ttf").to_vec(),
        );
        k.apply(ctx);
        Self {
            k,
            finder: false,
            page: std::env::args()
                .nth(2)
                .and_then(|s| s.parse().ok())
                .unwrap_or_default(),
            mode: 1,
            preset: 0,
            samples: 24,
            item: 0,
            sub: 0,
            nav: 0,
            radio: 0,
            enabled: true,
            guides: true,
            locked: false,
            fold: false,
            pop: false,
            dialog: false,
            palette: false,
            panel: false,
            duration: 0.68,
            low: 0.16,
            high: 0.82,
            number: 12.,
            envelope: [0.18, 0.76, 0.63, 0.24],
            ramp: vec![],
            ink: Color32::from_rgb(182, 191, 213),
            name: "Study 01".into(),
            notes: "Review the transition.".into(),
            query: String::new(),
            flags: vec![true, false, true],
            key: Some(Shortcut {
                modifiers: Modifiers::CTRL,
                key: Key::K,
            }),
            frame: 0,
            capture: std::env::args().nth(1),
        }
    }
    fn motion(&mut self, ui: &mut Ui) {
        let k = &self.k;
        k.dropdown(ui, "Preset", PRESETS, &mut self.preset);
        k.columns(ui, "motion", 2, |ui, i| {
            if i == 0 {
                k.section(ui, "Playback", |ui| {
                    k.segmented(ui, "cycle", &["Once", "Loop", "Mirror"], &mut self.mode);
                    k.toggle(ui, "Live preview", &mut self.enabled);
                });
                k.section(ui, "Timing", |ui| {
                    k.slider(ui, "Duration", &mut self.duration, 0.0..=1.0);
                    k.slider_int(ui, "Samples", &mut self.samples, 2..=64);
                    k.range(
                        ui,
                        "Work interval",
                        &mut self.low,
                        &mut self.high,
                        0.0..=1.0,
                    );
                });
                k.section(ui, "Display", |ui| {
                    k.checkbox(ui, "Show guides", &mut self.guides);
                    k.disabled(ui, true, |ui| {
                        k.checkbox(ui, "Lock to source", &mut self.locked);
                    });
                });
            } else {
                k.section(ui, "Envelope", |ui| {
                    k.curve(ui, "Response", &mut self.envelope);
                    let trace: Vec<_> = (0..65)
                        .map(|i| {
                            let x = i as f32 / 64.;
                            0.46 + 0.29 * (x * 10. - 0.7).sin() + 0.09 * (x * 22.).sin()
                        })
                        .collect();
                    k.plot(ui, "Sample trace", &trace);
                });
                k.section(ui, "Color ramp", |ui| {
                    k.gradient(ui, "Stops", &mut self.ramp);
                });
            }
        });
    }
    fn fields(&mut self, ui: &mut Ui) {
        let k = &self.k;
        k.columns(ui, "fields", 2, |ui, i| {
            if i == 0 {
                k.section(ui, "Text", |ui| {
                    k.input(ui, "Name", &mut self.name);
                    k.multiline(ui, "Notes", &mut self.notes, 72.);
                    k.search(ui, "Filter presets", &mut self.query);
                });
                k.section(ui, "Bindings", |ui| {
                    k.number(ui, "Offset", &mut self.number);
                    k.shortcut(ui, "Shortcut", &mut self.key);
                    k.color(ui, "Ink", &mut self.ink);
                });
            } else {
                k.section(ui, "Selection", |ui| {
                    k.searchable(ui, "Find preset", PRESETS, &mut self.preset);
                    k.multi_select(
                        ui,
                        "Channels",
                        &["Position", "Scale", "Opacity"],
                        &mut self.flags,
                    );
                    k.horizontal(ui, "direction", |ui| {
                        k.radio(ui, "Forward", &mut self.radio, 0);
                        k.radio(ui, "Reverse", &mut self.radio, 1);
                    });
                });
                k.section(ui, "Library", |ui| {
                    let matches: Vec<_> = PRESETS
                        .iter()
                        .copied()
                        .filter(|s| s.contains(&self.query))
                        .collect();
                    k.list_box(ui, "Presets", &matches, &mut self.item, 88.);
                });
            }
        });
    }
    fn layout(&mut self, ui: &mut Ui) {
        let k = &self.k;
        k.columns(ui, "layouts", 2, |ui, i| {
            if i == 0 {
                k.section(ui, "Navigation", |ui| {
                    k.nav_group(ui, "Views", |ui| {
                        k.icon_tabs(
                            ui,
                            "icons",
                            &[("Overview", "="), ("Add", "+"), ("Details", "…")],
                            &mut self.nav,
                        );
                    });
                    k.subtabs(ui, "sub", &["Local", "Shared"], &mut self.sub);
                });
                k.panel(ui, "nested", |ui| {
                    k.group(ui, "a", |ui| {
                        k.vertical(ui, "b", |ui| {
                            k.label(ui, "Nested layout");
                            k.spacer(ui, 4.);
                            k.muted(ui, "Group inside a panel");
                        })
                    })
                });
                k.collapsible(ui, "Details", &mut self.fold, |ui| {
                    k.label(ui, "Expanded content");
                    k.button(ui, "Action");
                });
            } else {
                k.section(ui, "Data", |ui| {
                    k.table(
                        ui,
                        "assets",
                        &["Asset", "Kind"],
                        &[&["Sequence", "Motion"], &["Swatches", "Color"]],
                    );
                    k.progress(ui, "Indexed", 0.72);
                });
                k.resizable(ui, "shelf", 112., |ui| {
                    k.muted(ui, "Resizable shelf");
                    k.grid(ui, "grid", 2, 4, |ui, i| {
                        k.label(ui, ["North", "East", "South", "West"][i]);
                    });
                });
                k.scroll(ui, "archive", 76., |ui| {
                    for s in PRESETS {
                        k.label(ui, s);
                    }
                });
            }
        });
    }
    fn overlays(&mut self, ui: &mut Ui) {
        let k = self.k.clone();
        k.columns(ui, "overlays", 2, |ui, i| {
            if i == 0 {
                k.section(ui, "Actions", |ui| {
                    let anchor = k.button(ui, "Open popup");
                    if anchor.clicked() {
                        self.pop = true;
                    }
                    k.popup(ui, &anchor, &mut self.pop, |ui| {
                        k.label(ui, "View options");
                        k.button(ui, "Done").clicked()
                    });
                    if k.button(ui, "Open dialog").clicked() {
                        self.dialog = true;
                    }
                    let r = k.button(ui, "Context actions");
                    k.context(&r, |ui| {
                        if k.button(ui, "Notify").clicked() {
                            k.notify(ui.ctx(), "Selection updated", 3.);
                            ui.close_menu();
                        }
                    });
                    k.tooltip(r, "Right-click for actions");
                    if k.icon_button(ui, "Notify", "+").clicked() {
                        k.notify(ui.ctx(), "Selection updated", 3.);
                    }
                });
                k.section(ui, "Appearance", |ui| {
                    if k.color(ui, "Accent", &mut self.k.theme.accent).changed() {
                        self.k.apply(ui.ctx());
                    }
                    if k.button(ui, "Reset theme").clicked() {
                        self.k = Kit::default();
                        self.k.apply(ui.ctx());
                    }
                });
            } else {
                k.section(ui, "Panels", |ui| {
                    if k.button(ui, "Floating palette").clicked() {
                        self.palette = true;
                    }
                    if k.button(ui, "Draggable notes").clicked() {
                        self.panel = true;
                    }
                });
                k.section(ui, "States", |ui| {
                    k.button(ui, "Interactive");
                    k.disabled(ui, true, |ui| {
                        k.button(ui, "Unavailable");
                    });
                    k.custom(ui, "extension", |ui| {
                        k.progress(ui, "Custom composition", 0.35)
                    });
                });
            }
        });
    }
}
impl eframe::App for Gallery {
    fn update(&mut self, ctx: &Context, _: &mut eframe::Frame) {
        let k = self.k.clone();
        k.workspace(ctx, |ui| {
            k.window_accent(ui, None);
            k.header(ui, "Atelier", "", |_| {});
            let mut selected = self.page;
            k.sidebar(
                ui,
                "gallery",
                &[
                    ("Motion", umber_ui::icons::MOTION),
                    ("Fields", umber_ui::icons::CONTROLS),
                    ("Layout", umber_ui::icons::GRID),
                    ("Overlays", umber_ui::icons::LAYERS),
                ],
                &mut selected,
                None,
                true,
                |ui, page| match page {
                    0 => self.motion(ui),
                    1 => self.fields(ui),
                    2 => self.layout(ui),
                    _ => self.overlays(ui),
                },
            );
            self.page = selected;
            if k.status_bar(ui, "Umber UI", "/  egui", true) {
                self.finder = true;
            }
        });
        let mut result = usize::MAX;
        k.floating(
            ctx,
            "Find a page",
            &mut self.finder,
            vec2(280., 200.),
            |ui| {
                k.searchable(
                    ui,
                    "Page",
                    &["Motion", "Fields", "Layout", "Overlays"],
                    &mut result,
                );
            },
        );
        if result < 4 {
            self.page = result;
            self.finder = false;
        }
        k.modal(ctx, "review", &mut self.dialog, |ui| {
            k.label(ui, "Apply these presentation settings?");
            ui.horizontal(|ui| {
                let apply = k.button(ui, "Apply").clicked();
                if apply {
                    k.notify(ctx, "Settings applied", 3.);
                }
                apply || k.button(ui, "Cancel").clicked()
            })
            .inner
        });
        k.floating(ctx, "Palette", &mut self.palette, vec2(260., 140.), |ui| {
            k.color(ui, "Ink", &mut self.ink);
        });
        k.draggable(ctx, "Notes", &mut self.panel, vec2(280., 180.), |ui| {
            k.multiline(ui, "Draft", &mut self.notes, 72.);
        });
        k.notifications(ctx);
        if let Some(path) = &self.capture {
            self.frame += 1;
            if self.frame == 12 {
                ctx.send_viewport_cmd(ViewportCommand::Screenshot(Default::default()));
            }
            let captured = ctx.input(|i| {
                i.events.iter().find_map(|e| {
                    if let Event::Screenshot { image, .. } = e {
                        Some(image.clone())
                    } else {
                        None
                    }
                })
            });
            if let Some(image) = captured {
                let mut encoder = png::Encoder::new(
                    BufWriter::new(File::create(path).expect("capture output")),
                    image.width() as u32,
                    image.height() as u32,
                );
                encoder.set_color(png::ColorType::Rgba);
                encoder.set_depth(png::BitDepth::Eight);
                let mut writer = encoder.write_header().unwrap();
                let pixels: Vec<u8> = image.pixels.iter().flat_map(|p| p.to_array()).collect();
                writer.write_image_data(&pixels).unwrap();
                writer.finish().unwrap();
                ctx.send_viewport_cmd(ViewportCommand::Close);
            }
            ctx.request_repaint();
        }
    }
}
fn main() -> eframe::Result {
    let width = std::env::args()
        .nth(3)
        .and_then(|s| s.parse::<f32>().ok())
        .unwrap_or(1040.)
        .max(280.);
    eframe::run_native(
        "Umber / egui",
        eframe::NativeOptions {
            viewport: ViewportBuilder::default().with_inner_size([width, 750.]),
            ..Default::default()
        },
        Box::new(|cc| Ok(Box::new(Gallery::new(&cc.egui_ctx)))),
    )
}
