# Building interfaces with Umber

Keep application state in the caller. Use the public C++ Ui or Rust Kit methods for rendering and bind controls to model fields. Both gallery entry points demonstrate a complete host integration, including font installation and overlay submission.

Use a workspace for pinned navigation. Submit accent_strip, header, sidebar and status_bar in order. Inside the sidebar content callback, use columns for responsive layouts and section for outlined groups with centered titles. Use stable IDs for repeated groups and floating windows. Sidebar tabs take an accessible display name for their tooltip and a glyph. The icons module supplies matching assets for both backends.

Use icon_button for a circular secondary action and handle its click to open a popup or call application code. Submit floating windows and notifications each frame. Retain the open flag in the model. Choose floating options for translucent, untitled or automatically sized palettes.

Framework changes belong in cpp and rust. Keep showcase-specific routes, copy and state in showcases. Match design/tokens.json, both Theme defaults, font assets and animation durations when changing geometry or color. Dimensions are logical pixels and animation times are milliseconds. Load fonts at the target scale and apply the same scale to C++ Ui. egui uses the host pixels-per-point setting.

Build both showcases after rendering changes. Both accept capture path, page index and width as positional arguments. Use a BMP destination for ImGui and PNG for egui. Compare captures at the same viewport and scale, including narrow layouts, selections and open overlays.
