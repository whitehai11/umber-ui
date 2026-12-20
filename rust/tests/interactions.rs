use umber_ui::{egui::*, Kit};
#[test]
fn state_bindings_and_responsive_columns() {
    let ctx = Context::default();
    let kit = Kit::default();
    kit.apply(&ctx);
    let mut enabled = false;
    let mut disabled = false;
    let (mut low, mut high) = (0.2, 0.8);
    let mut value = i32::MAX;
    let mut curve = [0.1, 0.4, 0.8, 0.3];
    let mut tick = 0;
    let mut rects = [Rect::NOTHING; 4];
    let mut xs = [0.; 2];
    let mut frame = |events: Vec<Event>, width: f32| {
        tick += 1;
        let input = RawInput {
            screen_rect: Some(Rect::from_min_size(Pos2::ZERO, vec2(width, 640.))),
            time: Some(tick as f64 / 60.),
            events,
            ..Default::default()
        };
        let output = ctx.run(input, |ctx| {
            kit.surface(ctx, |ui| {
                rects[0] = kit.toggle(ui, "Preview", &mut enabled).rect;
                kit.disabled(ui, true, |ui| {
                    rects[1] = kit.checkbox(ui, "Disabled", &mut disabled).rect
                });
                rects[2] = kit.range(ui, "Bounds", &mut low, &mut high, 0.0..=1.0).rect;
                kit.slider_int(ui, "Full range", &mut value, i32::MIN..=i32::MAX);
                rects[3] = kit.curve(ui, "Curve", &mut curve).rect;
                kit.columns(ui, "cols", 2, |ui, i| {
                    xs[i] = ui.cursor().min.x;
                    ui.label("Column");
                });
            })
        });
        assert!(!output.shapes.is_empty());
        (rects, xs)
    };
    let (r, x) = frame(vec![], 700.);
    assert!(x[1] > x[0] + 10.);
    let button = |p, pressed| Event::PointerButton {
        pos: p,
        button: PointerButton::Primary,
        pressed,
        modifiers: Modifiers::NONE,
    };
    for rect in &r[..2] {
        let p = rect.center();
        frame(vec![Event::PointerMoved(p), button(p, true)], 700.);
        frame(vec![button(p, false)], 700.);
    }
    let start = pos2(r[2].left() + r[2].width() * 0.2, r[2].center().y);
    let end = r[2].right_center();
    frame(vec![Event::PointerMoved(start), button(start, true)], 700.);
    frame(vec![Event::PointerMoved(end)], 700.);
    frame(vec![button(end, false)], 700.);
    let p = pos2(r[3].left() + r[3].width() / 3., r[3].top() + 10.);
    frame(vec![Event::PointerMoved(p), button(p, true)], 700.);
    frame(vec![button(p, false)], 700.);
    let (_, x) = frame(vec![], 320.);
    assert!((x[1] - x[0]).abs() < 1.);
    assert!(enabled && !disabled);
    assert_eq!(value, i32::MAX);
    assert!((low - high).abs() < 0.01);
    assert!(curve[1] > 0.8);
}

#[test]
fn popup_accepts_click_and_dismisses() {
    let ctx = Context::default();
    let kit = Kit::default();
    kit.apply(&ctx);
    let mut open = false;
    let mut selected = false;
    let mut anchor = Rect::NOTHING;
    let mut option = Rect::NOTHING;
    let mut tick = 0;
    let mut frame = |events: Vec<Event>| {
        tick += 1;
        let input = RawInput {
            screen_rect: Some(Rect::from_min_size(Pos2::ZERO, vec2(400., 400.))),
            time: Some(tick as f64 / 60.),
            events,
            ..Default::default()
        };
        let _ = ctx.run(input, |ctx| {
            kit.surface(ctx, |ui| {
                let r = kit.button(ui, "Options");
                anchor = r.rect;
                if r.clicked() {
                    open = !open;
                }
                kit.popup(ui, &r, &mut open, |ui| {
                    let v = kit.button(ui, "Select");
                    option = v.rect;
                    if v.clicked() {
                        selected = true;
                    }
                    v.clicked()
                });
            })
        });
        (open, selected, anchor, option)
    };
    let (_, _, a, _) = frame(vec![]);
    let btn = |p, pressed| Event::PointerButton {
        pos: p,
        button: PointerButton::Primary,
        pressed,
        modifiers: Modifiers::NONE,
    };
    let p = a.center();
    frame(vec![Event::PointerMoved(p), btn(p, true)]);
    assert!(frame(vec![btn(p, false)]).0);
    for _ in 0..15 {
        frame(vec![]);
    }
    let (_, _, _, o) = frame(vec![]);
    let p = o.center();
    frame(vec![Event::PointerMoved(p), btn(p, true)]);
    let (open, selected, _, _) = frame(vec![btn(p, false)]);
    assert!(!open && selected);
}
