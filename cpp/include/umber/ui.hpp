#pragma once
#include "theme.hpp"
#include <array>
#include <functional>
#include <string>
#include <unordered_map>
#include <vector>

namespace umber {
namespace icons {
inline constexpr char motion[] = u8"\ue000", controls[] = u8"\ue001",
                      grid[] = u8"\ue002", layers[] = u8"\ue003";
}
using Body = std::function<void()>;
using Items = std::vector<std::string>;
using Curve = std::array<float, 4>;
struct Stop {
  float at;
  ImVec4 color;
};
using Ramp = std::vector<Stop>;
struct Tab {
  std::string label;
  std::string icon;
};
struct Fonts {
  ImFont *regular = nullptr;
  ImFont *heading = nullptr;
  ImFont *small = nullptr;
  ImFont *symbols = nullptr;
};
Fonts load_fonts(const std::string &directory, const Theme &, float scale = 1);

class Ui {
public:
  Theme theme;
  Fonts fonts;
  float scale = 1;
  void begin_frame();
  float px(float logical) const { return logical * scale; }
  void surface(const char *id, Body);
  void window(const char *id, ImVec2 initial_size, Body, bool *open = nullptr);
  void child(const char *id, float height, Body);
  void accent_strip(float height = -1, bool window_edge = false);
  void sidebar(const char *id, const std::vector<Tab> &, int &selected,
               Body content, float width = -1, bool glow = true);
  void header(const char *title, const char *detail, Body actions = {});
  bool status_bar(const char *text, const char *detail, bool search = false);
  void footer(const char *text, const char *detail = "");
  void section(const char *title, Body);
  void panel(const char *id, Body);
  void group(const char *id, Body);
  void vertical(const char *id, Body);
  void horizontal(const char *id, const std::vector<Body> &cells);
  void columns(const char *id, const std::vector<Body> &cells);
  void grid(const char *id, int count, const std::vector<Body> &cells);
  void scroll(const char *id, float height, Body);
  void separator();
  void spacer(float height);
  void collapsible(const char *title, bool &open, Body);
  void resizable(const char *id, float initial_height, Body);
  bool tabs(const char *id, const Items &, int &selected);
  bool icon_tabs(const char *id, const std::vector<Tab> &, int &selected);
  bool subtabs(const char *id, const Items &, int &);
  void nav_group(const char *title, Body);
  bool segmented(const char *id, const Items &, int &);
  bool checkbox(const char *, bool &);
  bool toggle(const char *, bool &);
  bool button(const char *);
  bool icon_button(const char *id, const char *glyph);
  bool slider(const char *, float &, float min, float max);
  bool slider_int(const char *, int &, int min, int max);
  bool range(const char *, float &low, float &high, float min, float max);
  bool dropdown(const char *, const Items &, int &);
  bool multi_select(const char *, const Items &, std::vector<bool> &);
  bool searchable(const char *, const Items &, int &);
  bool radio(const char *, int &selected, int value);
  bool input(const char *, std::string &);
  bool number(const char *, float &);
  bool multiline(const char *, std::string &, float height = 72);
  bool color(const char *, ImVec4 &);
  bool shortcut(const char *, ImGuiKeyChord &);
  bool curve(const char *, Curve &);
  bool gradient(const char *, Ramp &);
  void plot(const char *, const std::vector<float> &);
  void progress(const char *, float fraction);
  void table(const char *id, const Items &headers,
             const std::vector<Items> &rows);
  bool list_box(const char *, const Items &, int &, float height = 88);
  bool search(const char *, std::string &);
  void context(const char *id, Body);
  void popup(const char *id, bool &open, Body);
  void modal(const char *id, bool &open, Body);
  void tooltip(const char *);
  void notify(const char *text, float seconds = 3);
  void notifications();
  struct FloatingOptions {
    bool title_bar = true, strip = false, auto_size = false;
    float opacity = 1;
    ImVec2 initial_position{-1, -1};
  };
  void floating(const char *id, bool &open, ImVec2 size,
                FloatingOptions options, Body);
  void floating(const char *id, bool &open, ImVec2 size, Body);
  void draggable(const char *id, bool &open, ImVec2 size, Body);
  void label(const char *);
  void muted(const char *);
  void disabled(bool disabled, Body);
  void custom(const char *id, Body);
  float animate(ImGuiID id, float target, float duration_ms);
  static ImVec4 mix(ImVec4 a, ImVec4 b, float t);

private:
  bool choice(const char *, const Items &, int *, std::vector<bool> *,
              bool filter);
  bool rail(const char *, double &, double, double, bool integral,
            double *upper);
  bool tab_row(const char *, const std::vector<Tab> &, int &, bool compact);
  std::unordered_map<ImGuiID, std::string> queries_;
  std::string notice_;
  double notice_end_ = 0;
};
} // namespace umber
