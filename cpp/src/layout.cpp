#include <algorithm>
#include <cmath>
#include <umber/ui.hpp>

namespace umber {
namespace I = ImGui;
Fonts load_fonts(const std::string &dir, const Theme &t, float s) {
  auto atlas = I::GetIO().Fonts;
  static const ImWchar ranges[] = {32, 255, 0x2000, 0x206f, 0x2212, 0x2212, 0};
  constexpr float em_to_cell = 1.35f;
  ImFontConfig config;
  config.RasterizerMultiply = 1.08f;
  return {atlas->AddFontFromFileTTF((dir + "/OpenSans-Regular.ttf").c_str(),
                                    t.body * s * em_to_cell, &config, ranges),
          atlas->AddFontFromFileTTF((dir + "/OpenSans-Semibold.ttf").c_str(),
                                    t.title * s * em_to_cell, &config, ranges),
          atlas->AddFontFromFileTTF((dir + "/OpenSans-Regular.ttf").c_str(),
                                    t.small * s * em_to_cell, &config, ranges)};
}
ImVec4 Ui::mix(ImVec4 a, ImVec4 b, float t) {
  return {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t,
          a.w + (b.w - a.w) * t};
}
float Ui::animate(ImGuiID id, float target, float ms) {
  auto storage = I::GetStateStorage();
  float previous = storage->GetFloat(id, target);
  float t =
      ms <= 0 ? 1 : -std::expm1(-4.60517f * I::GetIO().DeltaTime * 1000 / ms);
  float value = previous + (target - previous) * t;
  if (std::abs(value - target) < 0.001f)
    value = target;
  storage->SetFloat(id, value);
  return value;
}
void Ui::begin_frame() {
  auto &s = I::GetStyle();
  s.AntiAliasedFill = true;
  s.AntiAliasedLines = true;
  s.AntiAliasedLinesUseTex = false;
  s.CircleTessellationMaxError = 0.08f;
  auto &t = theme;
  I::GetIO().ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
  s.WindowPadding = {px(t.pad), px(t.pad)};
  s.FramePadding = {px(t.gap), px(t.unit)};
  s.ItemSpacing = {px(t.gap), px(t.gap)};
  s.ItemInnerSpacing = {px(t.gap), px(t.unit)};
  s.CellPadding = {px(t.unit), px(t.unit)};
  s.WindowRounding = s.ChildRounding = px(t.panel_radius);
  s.FrameRounding = s.PopupRounding = px(t.radius);
  s.WindowBorderSize = s.FrameBorderSize = s.ChildBorderSize =
      s.PopupBorderSize = px(t.border);
  s.ScrollbarSize = px(t.scrollbar);
  s.DisabledAlpha = t.disabled_opacity;
  auto &c = s.Colors;
  for (auto i : {ImGuiCol_FrameBg, ImGuiCol_Button, ImGuiCol_Header,
                 ImGuiCol_TitleBg, ImGuiCol_TitleBgActive})
    c[i] = t.field;
  for (auto i : {ImGuiCol_FrameBgHovered, ImGuiCol_ButtonHovered,
                 ImGuiCol_HeaderHovered, ImGuiCol_ResizeGripHovered})
    c[i] = t.hover;
  for (auto i : {ImGuiCol_FrameBgActive, ImGuiCol_ButtonActive,
                 ImGuiCol_HeaderActive, ImGuiCol_ScrollbarGrabHovered})
    c[i] = t.active;
  for (auto i : {ImGuiCol_Border, ImGuiCol_Separator, ImGuiCol_TableBorderLight,
                 ImGuiCol_TableBorderStrong, ImGuiCol_ResizeGrip,
                 ImGuiCol_ScrollbarGrab})
    c[i] = t.line;
  for (auto i : {ImGuiCol_NavCursor, ImGuiCol_CheckMark, ImGuiCol_SliderGrab,
                 ImGuiCol_SliderGrabActive, ImGuiCol_ResizeGripActive,
                 ImGuiCol_ScrollbarGrabActive})
    c[i] = t.accent;
  c[ImGuiCol_WindowBg] = c[ImGuiCol_ScrollbarBg] = t.canvas;
  c[ImGuiCol_PopupBg] = c[ImGuiCol_ChildBg] = t.panel;
  c[ImGuiCol_Text] = t.text;
  c[ImGuiCol_TextDisabled] = t.muted;
  c[ImGuiCol_TableHeaderBg] = t.field;
  c[ImGuiCol_TextSelectedBg] = t.active;
}
void Ui::surface(const char *id, Body body) {
  auto vp = I::GetMainViewport();
  I::SetNextWindowPos(vp->WorkPos);
  I::SetNextWindowSize(vp->WorkSize);
  if (I::Begin(id, nullptr,
               ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                   ImGuiWindowFlags_NoMove |
                   ImGuiWindowFlags_NoSavedSettings)) {
    I::PushFont(fonts.regular);
    I::PushItemWidth(-FLT_MIN);
    body();
    I::PopItemWidth();
    I::PopFont();
  }
  I::End();
}
void Ui::window(const char *id, ImVec2 size, Body body, bool *open) {
  I::SetNextWindowSize({px(size.x), px(size.y)}, ImGuiCond_FirstUseEver);
  I::SetNextWindowSizeConstraints({px(theme.column_min), px(theme.chart)},
                                  {FLT_MAX, FLT_MAX});
  if (I::Begin(id, open, ImGuiWindowFlags_NoTitleBar)) {
    I::PushFont(fonts.regular);
    I::PushItemWidth(-FLT_MIN);
    body();
    I::PopItemWidth();
    I::PopFont();
  }
  I::End();
}
void Ui::group(const char *id, Body b) {
  I::PushID(id);
  I::BeginGroup();
  b();
  I::EndGroup();
  I::PopID();
}
void Ui::vertical(const char *id, Body b) { group(id, b); }
void Ui::custom(const char *id, Body b) { group(id, b); }
void Ui::horizontal(const char *id, const std::vector<Body> &cells) {
  group(id, [&] {
    int n = 0;
    for (auto &c : cells) {
      if (n)
        I::SameLine();
      I::PushID(n++);
      I::BeginGroup();
      c();
      I::EndGroup();
      I::PopID();
    }
  });
}
void Ui::grid(const char *id, int count, const std::vector<Body> &cells) {
  count = std::clamp(count, 1, 64);
  if (I::BeginTable(id, count,
                    ImGuiTableFlags_SizingStretchSame |
                        ImGuiTableFlags_NoPadOuterX)) {
    int n = 0;
    for (auto &c : cells) {
      I::TableNextColumn();
      I::PushID(n++);
      I::PushItemWidth(-FLT_MIN);
      c();
      I::PopItemWidth();
      I::PopID();
    }
    I::EndTable();
  }
}
void Ui::columns(const char *id, const std::vector<Body> &cells) {
  int fit = static_cast<int>((I::GetContentRegionAvail().x + px(theme.gap)) /
                             px(theme.column_min + theme.gap));
  grid(id, std::max(1, std::min(fit, int(cells.size()))), cells);
}
void Ui::child(const char *id, float h, Body b) {
  if (I::BeginChild(id, {0, px(h)}, ImGuiChildFlags_Borders)) {
    I::PushItemWidth(-FLT_MIN);
    b();
    I::PopItemWidth();
  }
  I::EndChild();
}
void Ui::scroll(const char *id, float h, Body b) { child(id, h, b); }
void Ui::resizable(const char *id, float h, Body b) {
  if (I::BeginChild(id, {0, px(h)},
                    ImGuiChildFlags_Borders | ImGuiChildFlags_ResizeY)) {
    I::PushItemWidth(-FLT_MIN);
    b();
    I::PopItemWidth();
  }
  I::EndChild();
}
void Ui::panel(const char *id, Body b) {
  if (I::BeginChild(id, {0, 0},
                    ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_Borders)) {
    I::PushItemWidth(-FLT_MIN);
    b();
    I::PopItemWidth();
  }
  I::EndChild();
}
void Ui::section(const char *title, Body b) {
  panel(title, [&] {
    muted(title);
    separator();
    b();
  });
}
void Ui::label(const char *s) { I::TextUnformatted(s); }
void Ui::muted(const char *s) {
  I::PushStyleColor(ImGuiCol_Text, theme.muted);
  label(s);
  I::PopStyleColor();
}
void Ui::separator() { I::Separator(); }
void Ui::spacer(float h) { I::Dummy({0, px(h)}); }
void Ui::header(const char *title, const char *detail, Body actions) {
  I::AlignTextToFramePadding();
  I::PushFont(fonts.heading);
  label(title);
  I::PopFont();
  if (*detail) {
    I::SameLine();
    muted(detail);
  }
  if (actions) {
    I::SameLine();
    actions();
  }
  separator();
}
void Ui::footer(const char *s, const char *detail) {
  separator();
  I::PushFont(fonts.small);
  muted(s);
  if (*detail) {
    I::SameLine();
    muted(detail);
  }
  I::PopFont();
}
void Ui::disabled(bool d, Body b) {
  I::BeginDisabled(d);
  b();
  I::EndDisabled();
}
void Ui::collapsible(const char *title, bool &open, Body b) {
  I::PushID(title);
  if (button(title))
    open = !open;
  float t = animate(I::GetID("reveal"), open ? 1 : 0, theme.transition_ms);
  if (t > 0) {
    auto store = I::GetStateStorage();
    auto key = I::GetID("measure");
    float h = store->GetFloat(key, px(theme.chart));
    if (I::BeginChild("body", {0, std::max(1.f, h * t)}, 0,
                      ImGuiWindowFlags_NoScrollbar |
                          ImGuiWindowFlags_NoScrollWithMouse)) {
      float y = I::GetCursorPosY();
      disabled(!open, b);
      store->SetFloat(key, std::max(1.f, I::GetCursorPosY() - y));
    }
    I::EndChild();
  }
  I::PopID();
}
void Ui::nav_group(const char *title, Body b) {
  group(title, [&] {
    muted(title);
    b();
  });
}
bool Ui::tab_row(const char *id, const std::vector<Tab> &items, int &selected,
                 bool compact) {
  bool changed = false;
  I::PushID(id);
  for (size_t n = 0; n < items.size(); ++n) {
    if (n)
      I::SameLine(0, px(theme.unit));
    I::PushID(int(n));
    const auto &item = items[n];
    bool active = selected == int(n);
    float a =
        animate(I::GetID("selection"), active ? 1 : 0, theme.transition_ms);
    I::PushStyleColor(ImGuiCol_Button, mix(theme.canvas, theme.active, a));
    if (I::Button(item.icon.empty() ? item.label.c_str() : item.icon.c_str(),
                  {0, px(theme.height)})) {
      changed = !active;
      selected = int(n);
    }
    if (!compact && a > 0) {
      auto l = I::GetItemRectMin(), r = I::GetItemRectMax();
      I::GetWindowDrawList()->AddLine(
          {l.x, r.y}, r, I::GetColorU32(mix(theme.line, theme.accent, a)),
          px(theme.border));
    }
    if (!item.icon.empty())
      tooltip(item.label.c_str());
    I::PopStyleColor();
    I::PopID();
  }
  I::PopID();
  return changed;
}
static std::vector<Tab> as_tabs(const Items &a) {
  std::vector<Tab> v;
  for (auto &s : a)
    v.push_back({s, {}});
  return v;
}
bool Ui::tabs(const char *id, const Items &a, int &n) {
  return tab_row(id, as_tabs(a), n, false);
}
bool Ui::subtabs(const char *id, const Items &a, int &n) {
  return tab_row(id, as_tabs(a), n, true);
}
bool Ui::segmented(const char *id, const Items &a, int &n) {
  return subtabs(id, a, n);
}
bool Ui::icon_tabs(const char *id, const std::vector<Tab> &v, int &n) {
  return tab_row(id, v, n, false);
}
void Ui::floating(const char *id, bool &open, ImVec2 size, Body b) {
  if (!open)
    return;
  I::SetNextWindowSize({px(size.x), px(size.y)}, ImGuiCond_FirstUseEver);
  if (I::Begin(id, &open)) {
    I::PushItemWidth(-FLT_MIN);
    b();
    I::PopItemWidth();
  }
  I::End();
}
void Ui::draggable(const char *id, bool &open, ImVec2 size, Body b) {
  floating(id, open, size, b);
}
}
