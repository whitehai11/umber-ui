#include <algorithm>
#include <cmath>
#include <imgui_internal.h>
#include <umber/ui.hpp>

namespace umber {
namespace I = ImGui;
Fonts load_fonts(const std::string &dir, const Theme &t, float s) {
  auto atlas = I::GetIO().Fonts;
  static const ImWchar ranges[] = {32, 255, 0x2000, 0x206f, 0x2212, 0x2212, 0};
  constexpr float em_to_cell = 1.35f;
  ImFontConfig config;
  config.RasterizerMultiply = 1.08f;
  static const ImWchar icons[] = {0xe000, 0xe003, 0};
  return {atlas->AddFontFromFileTTF((dir + "/OpenSans-Regular.ttf").c_str(),
                                    t.body * s * em_to_cell, &config, ranges),
          atlas->AddFontFromFileTTF((dir + "/OpenSans-Semibold.ttf").c_str(),
                                    t.title * s * em_to_cell, &config, ranges),
          atlas->AddFontFromFileTTF((dir + "/OpenSans-Regular.ttf").c_str(),
                                    t.small * s * em_to_cell, &config, ranges),
          atlas->AddFontFromFileTTF((dir + "/UmberSymbols.ttf").c_str(),
                                    t.nav_icon * s, &config, icons)};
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
    I::PushFont(fonts.heading);
    I::SetCursorPosX(I::GetCursorPosX() +
                     std::max(0.f, (I::GetContentRegionAvail().x -
                                    I::CalcTextSize(title).x) /
                                       2));
    label(title);
    I::PopFont();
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
void Ui::accent_strip(float height, bool window_edge) {
  ImVec2 a = I::GetCursorScreenPos();
  ImVec2 size{I::GetContentRegionAvail().x,
              px(height < 0 ? theme.strip_height : height)};
  if (size.y <= 0 || size.x <= 0)
    return;
  auto d = I::GetWindowDrawList();
  if (window_edge) {
    a = I::GetWindowPos();
    size.x = I::GetWindowWidth();
    d->PushClipRect(a, {a.x + size.x, a.y + size.y}, false);
  }
  int first = d->VtxBuffer.Size;
  ImVec2 b{a.x + size.x, a.y + size.y};
  d->AddRectFilled(a, b, I::GetColorU32(theme.handle), px(theme.panel_radius),
                   ImDrawFlags_RoundCornersTop);
  I::ShadeVertsLinearColorGradientKeepAlpha(
      d, first, d->VtxBuffer.Size, a, {b.x, a.y},
      I::GetColorU32(theme.accent_start), I::GetColorU32(theme.accent_end));
  if (window_edge) {
    d->PopClipRect();
    I::SetCursorScreenPos(
        {I::GetCursorScreenPos().x, a.y + size.y + px(theme.unit)});
  } else
    I::Dummy(size);
}
void Ui::sidebar(const char *id, const std::vector<Tab> &tabs, int &selected,
                 Body content, float width, bool glow) {
  I::PushID(id);
  float h = std::max(px(theme.height), I::GetContentRegionAvail().y -
                                           px(theme.height + theme.gap));
  float w = px(width < 0 ? theme.sidebar_width : width);
  I::PushStyleColor(ImGuiCol_ChildBg, theme.sidebar);
  if (I::BeginChild("navigation", {w, h})) {
    for (int i = 0; i < int(tabs.size()); ++i) {
      I::PushID(i);
      auto a = I::GetCursorScreenPos();
      if (I::InvisibleButton("item", {w, w}, ImGuiButtonFlags_EnableNav))
        selected = i;
      auto d = I::GetWindowDrawList();
      float on =
          animate(I::GetID("selected"), selected == i, theme.transition_ms);
      auto base = I::IsItemHovered() ? theme.hover : theme.sidebar;
      d->AddRectFilled(a, {a.x + w, a.y + w},
                       I::GetColorU32(mix(base, theme.field, on)));
      ImVec2 center{a.x + w / 2, a.y + w / 2};
      if (glow && on > 0) {
        auto tint = theme.accent;
        tint.w = .012f * on;
        for (int ring = 1; ring <= 8; ++ring)
          d->AddCircleFilled(center, px(theme.nav_icon) * (.30f + .07f * ring),
                             I::GetColorU32(tint));
      }
      auto font = (fonts.symbols && tabs[i].icon.size() == 3 &&
                   (unsigned char)tabs[i].icon[0] == 0xee)
                      ? fonts.symbols
                      : I::GetFont();
      float size = px(theme.nav_icon);
      auto glyph = tabs[i].icon.c_str();
      auto box = font->CalcTextSizeA(size, FLT_MAX, 0, glyph);
      d->AddText(font, size, {center.x - box.x / 2, center.y - box.y / 2},
                 I::GetColorU32(mix(theme.icon_idle, theme.icon_active, on)),
                 glyph);
      tooltip(tabs[i].label.c_str());
      I::PopID();
    }
  }
  I::EndChild();
  I::PopStyleColor();
  I::SameLine();
  I::PushStyleColor(ImGuiCol_ChildBg, theme.canvas);
  bool visible = I::BeginChild("content", {0, h});
  I::PopStyleColor();
  if (visible) {
    I::PushItemWidth(-FLT_MIN);
    content();
    I::PopItemWidth();
  }
  I::EndChild();
  I::PopID();
}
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
void Ui::footer(const char *s, const char *detail) { status_bar(s, detail); }
bool Ui::status_bar(const char *s, const char *detail, bool search) {
  separator();
  I::PushFont(fonts.small);
  muted(s);
  if (*detail) {
    I::SameLine();
    muted(detail);
  }
  I::PopFont();
  if (!search)
    return false;
  I::SameLine();
  I::SetCursorPosX(
      I::GetCursorPosX() +
      std::max(0.f, I::GetContentRegionAvail().x - px(theme.icon)));
  bool pressed = I::InvisibleButton(
      "##search", {px(theme.icon), px(theme.icon)}, ImGuiButtonFlags_EnableNav);
  auto a = I::GetItemRectMin();
  float r = px(theme.icon) * .28f;
  ImVec2 c{a.x + r * 1.35f, a.y + r * 1.35f};
  auto ink =
      I::GetColorU32(I::IsItemHovered() ? theme.icon_active : theme.icon_idle);
  auto d = I::GetWindowDrawList();
  d->AddCircle(c, r, ink, 0, px(theme.border * 1.5f));
  d->AddLine({c.x + r * .7f, c.y + r * .7f}, {c.x + r * 1.7f, c.y + r * 1.7f},
             ink, px(theme.border * 1.5f));
  tooltip("Search");
  return pressed;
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
  floating(id, open, size, FloatingOptions{}, b);
}
void Ui::floating(const char *id, bool &open, ImVec2 size,
                  FloatingOptions options, Body b) {
  if (!open)
    return;
  I::SetNextWindowSize({px(size.x), px(size.y)}, ImGuiCond_FirstUseEver);
  if (options.initial_position.x >= 0 && options.initial_position.y >= 0)
    I::SetNextWindowPos(
        {px(options.initial_position.x), px(options.initial_position.y)},
        ImGuiCond_FirstUseEver);
  I::SetNextWindowBgAlpha(std::clamp(options.opacity, 0.f, 1.f));
  if (I::Begin(
          id, &open,
          (options.title_bar ? 0 : ImGuiWindowFlags_NoTitleBar) |
              (options.auto_size ? ImGuiWindowFlags_AlwaysAutoResize : 0))) {
    if (options.strip)
      accent_strip();
    I::PushItemWidth(-FLT_MIN);
    b();
    I::PopItemWidth();
  }
  I::End();
}
void Ui::draggable(const char *id, bool &open, ImVec2 size, Body b) {
  floating(id, open, size, b);
}
} // namespace umber
