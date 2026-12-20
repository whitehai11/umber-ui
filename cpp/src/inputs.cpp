#include "paint.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <imgui.h>
#include <imgui_internal.h>
#include <misc/cpp/imgui_stdlib.h>
#include <umber/ui.hpp>

namespace umber {
namespace I = ImGui;
bool Ui::button(const char *text) {
  I::PushID(text);
  auto p = I::GetCursorScreenPos();
  ImVec2 size{I::CalcTextSize(text).x + 2 * px(theme.gap), px(theme.height)};
  bool hot = I::IsMouseHoveringRect(p, {p.x + size.x, p.y + size.y}) &&
             I::IsWindowHovered();
  float h = animate(I::GetID("hover"), hot ? 1 : 0, theme.hover_ms);
  float a = animate(I::GetID("down"), hot && I::IsMouseDown(0) ? 1 : 0,
                    theme.active_ms);
  auto fill = mix(mix(theme.field, theme.hover, h), theme.active, a);
  for (auto c :
       {ImGuiCol_Button, ImGuiCol_ButtonHovered, ImGuiCol_ButtonActive})
    I::PushStyleColor(c, fill);
  bool pressed = I::Button(text, size);
  I::PopStyleColor(3);
  I::PopID();
  return pressed;
}
bool Ui::icon_button(const char *id, const char *glyph) {
  I::PushID(id);
  float size = px(theme.height);
  bool hit =
      I::InvisibleButton("action", {size, size}, ImGuiButtonFlags_EnableNav);
  auto a = I::GetItemRectMin();
  ImVec2 center{a.x + size / 2, a.y + size / 2};
  float hot = animate(I::GetID("hover"), I::IsItemHovered(), theme.hover_ms);
  auto d = I::GetWindowDrawList();
  d->AddCircleFilled(center, size / 2 - px(theme.border),
                     I::GetColorU32(mix(theme.panel, theme.hover, hot)));
  d->AddCircle(center, size / 2 - px(theme.border),
               I::GetColorU32(I::IsItemFocused() ? theme.accent : theme.line),
               0, px(theme.border));
  auto box = I::CalcTextSize(glyph);
  d->AddText({center.x - box.x / 2, center.y - box.y / 2},
             I::GetColorU32(theme.muted), glyph);
  tooltip(id);
  I::PopID();
  return hit;
}
namespace {
bool mark(Ui &ui, const char *s, bool checked, bool circle) {
  auto &t = ui.theme;
  I::PushID(s);
  float side = ui.px(t.icon), h = ui.px(t.height);
  auto p = I::GetCursorScreenPos();
  auto text = I::CalcTextSize(s);
  bool hit = I::InvisibleButton("mark", {side + ui.px(t.gap) + text.x, h},
                                ImGuiButtonFlags_EnableNav);
  auto d = I::GetWindowDrawList();
  float x = p.x + side / 2, y = p.y + h / 2;
  float hot =
      ui.animate(I::GetID("hover"), I::IsItemHovered() ? 1 : 0, t.hover_ms);
  auto bg = I::GetColorU32(Ui::mix(t.field, t.hover, hot));
  auto line = I::GetColorU32(I::IsItemFocused() ? t.accent : t.line);
  auto fg = I::GetColorU32(t.accent);
  if (circle) {
    d->AddCircleFilled({x, y}, side / 2, bg);
    d->AddCircle({x, y}, side / 2, line, 0, ui.px(t.border));
    if (checked)
      d->AddCircleFilled({x, y}, side / 4, fg);
  } else {
    ImVec2 a{p.x, y - side / 2}, b{p.x + side, y + side / 2};
    float on =
        ui.animate(I::GetID("selected"), checked ? 1.f : 0.f, t.active_ms);
    bg = I::GetColorU32(Ui::mix(Ui::mix(t.field, t.hover, hot), t.accent, on));
    fg = I::GetColorU32(t.handle);
    d->AddRectFilled(a, b, bg, ui.px(t.radius));
    d->AddRect(a, b, line, ui.px(t.radius), 0, ui.px(t.border));
    if (checked) {
      ImVec2 mid{x - side * .08f, y + side * .24f};
      d->AddLine({p.x + side * .14f, y}, mid, fg, ui.px(t.border * 1.5f));
      d->AddLine(mid, {b.x - side * .12f, a.y + side * .2f}, fg,
                 ui.px(t.border * 1.5f));
    }
  }
  d->AddText({p.x + side + ui.px(t.gap), p.y + (h - text.y) / 2},
             I::GetColorU32(t.text), s);
  I::PopID();
  return hit;
}
} // namespace
bool Ui::checkbox(const char *s, bool &v) {
  if (mark(*this, s, v, false)) {
    v = !v;
    return true;
  }
  return false;
}
bool Ui::toggle(const char *s, bool &v) {
  I::PushID(s);
  auto p = I::GetCursorScreenPos();
  float h = px(theme.icon), w = h * 1.9f;
  float row = std::max(px(theme.height), I::GetTextLineHeight());
  bool hit = I::InvisibleButton("switch",
                                {w + px(theme.gap) + I::CalcTextSize(s).x, row},
                                ImGuiButtonFlags_EnableNav);
  if (hit)
    v = !v;
  auto d = I::GetWindowDrawList();
  float a = animate(I::GetID("on"), v ? 1 : 0, theme.transition_ms);
  float y = p.y + row / 2;
  auto bg =
      mix(I::IsItemHovered() ? theme.hover : theme.field, theme.accent, a);
  d->AddRectFilled({p.x, y - h / 2}, {p.x + w, y + h / 2}, I::GetColorU32(bg),
                   h / 2);
  d->AddCircleFilled({p.x + h / 2 + (w - h) * a, y},
                     h / 2 - px(theme.border * 2),
                     I::GetColorU32(mix(theme.muted, theme.canvas, a)));
  d->AddText(
      {p.x + w + px(theme.gap), p.y + (row - I::GetTextLineHeight()) / 2},
      I::GetColorU32(theme.text), s);
  I::PopID();
  return hit;
}
bool Ui::rail(const char *name, double &v, double min, double max,
              bool integral, double *upper) {
  I::PushID(name);
  label(name);
  char out[80];
  if (upper)
    std::snprintf(out, sizeof out, "%.2f – %.2f", v, *upper);
  else
    std::snprintf(out, sizeof out, integral ? "%.0f" : "%.2f", v);
  I::SameLine();
  I::SetCursorPosX(std::max(I::GetCursorPosX(),
                            I::GetCursorPosX() + I::GetContentRegionAvail().x -
                                I::CalcTextSize(out).x));
  muted(out);
  auto p = I::GetCursorScreenPos();
  float w = std::max(2 * px(theme.knob) + 1, I::GetContentRegionAvail().x);
  float r = px(theme.knob), left = p.x + r, length = w - 2 * r,
        y = p.y + px(theme.icon) / 2;
  auto x = [&](double f) {
    return left + length * float(max > min ? std::clamp((f - min) / (max - min),
                                                        0., 1.)
                                           : 0);
  };
  I::InvisibleButton("track", {w, px(theme.icon)}, ImGuiButtonFlags_EnableNav);
  auto store = I::GetStateStorage();
  auto key = I::GetID("endpoint");
  bool hi = upper && store->GetBool(key);
  float mouse = I::GetIO().MousePos.x;
  if (upper && I::IsItemClicked()) {
    hi = std::abs(mouse - x(*upper)) < std::abs(mouse - x(v));
    store->SetBool(key, hi);
  }
  if (upper && I::IsItemFocused() && I::IsKeyPressed(ImGuiKey_Space)) {
    hi = !hi;
    store->SetBool(key, hi);
  }
  double &f = hi ? *upper : v;
  double before = f;
  if (max > min) {
    if (I::IsItemActive() && I::IsMouseDown(0))
      f = min + (max - min) * std::clamp((mouse - left) / length, 0.f, 1.f);
    if (I::IsItemFocused()) {
      double step = integral ? 1 : (max - min) / 100;
      for (auto k : {ImGuiKey_LeftArrow, ImGuiKey_RightArrow}) {
        I::SetItemKeyOwner(k);
        if (I::IsKeyPressed(k))
          f += (k == ImGuiKey_LeftArrow ? -step : step);
      }
    }
    f = std::clamp(integral ? std::round(f) : f, hi ? v : min,
                   upper && !hi ? *upper : max);
  }
  auto d = I::GetWindowDrawList();
  float t = px(theme.track);
  auto displayed_x = [&](const char *id, double value) {
    float normalized =
        max > min ? float(std::clamp((value - min) / (max - min), 0., 1.)) : 0;
    return left + length * animate(I::GetID(id), normalized, theme.active_ms);
  };
  float low_x = displayed_x("lower position", v);
  float high_x = upper ? displayed_x("upper position", *upper) : low_x;
  auto track = [&](float start, float end, ImVec4 color) {
    if (end > start) {
      float top = std::round(y - t / 2);
      d->AddRectFilled({start, top}, {end, top + t}, I::GetColorU32(color),
                       t / 2);
    }
  };
  track(left, left + length, theme.grid);
  float start = upper ? low_x : left;
  if (high_x > start) {
    int first = d->VtxBuffer.Size;
    track(start, high_x, theme.accent);
    I::ShadeVertsLinearColorGradientKeepAlpha(
        d, first, d->VtxBuffer.Size, {start, y}, {high_x, y},
        I::GetColorU32(theme.accent_start), I::GetColorU32(theme.accent_end));
  }
  float active =
      animate(I::GetID("drag"), I::IsItemActive() ? 1 : 0, theme.active_ms);
  auto knob = I::GetColorU32(mix(theme.handle, theme.accent, active));
  if (theme.show_slider_handle || upper || I::IsItemHovered() ||
      I::IsItemActive())
    detail::handle(*d, {low_x, y}, r, knob);
  if (upper)
    detail::handle(*d, {high_x, y}, r, knob);
  I::PopID();
  return before != f;
}
bool Ui::slider(const char *s, float &v, float a, float b) {
  double f = v;
  bool changed = rail(s, f, a, b, false, nullptr);
  v = float(f);
  return changed;
}
bool Ui::slider_int(const char *s, int &v, int a, int b) {
  double f = v;
  bool changed = rail(s, f, a, b, true, nullptr);
  v = int(f);
  return changed;
}
bool Ui::range(const char *s, float &l, float &h, float a, float b) {
  double low = l, high = h;
  bool changed = rail(s, low, a, b, false, &high);
  l = float(low);
  h = float(high);
  return changed;
}
bool Ui::choice(const char *s, const Items &items, int *sel,
                std::vector<bool> *checks, bool filter) {
  I::PushID(s);
  label(s);
  std::string preview;
  if (checks) {
    checks->resize(items.size());
    for (size_t i = 0; i < items.size(); i++)
      if ((*checks)[i]) {
        if (!preview.empty())
          preview += ", ";
        preview += items[i];
      }
  } else if (*sel >= 0 && size_t(*sel) < items.size())
    preview = items[*sel];
  if (preview.empty())
    preview = "Select…";
  auto st = I::GetStateStorage();
  auto state = I::GetID("expanded");
  bool open = st->GetBool(state), changed = false;
  float width = std::max(px(theme.height), I::GetContentRegionAvail().x);
  auto p = I::GetCursorScreenPos();
  float h = px(theme.height);
  if (I::InvisibleButton("select", {width, h}, ImGuiButtonFlags_EnableNav))
    open = !open;
  auto d = I::GetWindowDrawList();
  auto end = I::GetItemRectMax();
  float hot =
      animate(I::GetID("hot"), I::IsItemHovered() ? 1 : 0, theme.hover_ms);
  d->AddRectFilled(p, end, I::GetColorU32(mix(theme.field, theme.hover, hot)),
                   px(theme.radius));
  d->AddRect(p, end,
             I::GetColorU32(I::IsItemFocused() ? theme.accent : theme.line),
             px(theme.radius), 0, px(theme.border));
  d->PushClipRect(p, {end.x - h, end.y}, true);
  d->AddText({p.x + px(theme.gap), p.y + (h - I::GetTextLineHeight()) / 2},
             I::GetColorU32(theme.text), preview.c_str());
  d->PopClipRect();
  float cx = end.x - px(theme.pad), cy = p.y + h / 2, r = px(theme.unit);
  d->AddLine({cx - r, cy - r / 2}, {cx, cy + r / 2},
             I::GetColorU32(theme.muted), px(theme.border));
  d->AddLine({cx, cy + r / 2}, {cx + r, cy - r / 2},
             I::GetColorU32(theme.muted), px(theme.border));
  I::PushID("options");
  bool visible = I::IsPopupOpen("options");
  I::PopID();
  if (open || visible) {
    auto vp = I::GetMainViewport();
    float bottom = vp->WorkPos.y + vp->WorkSize.y;
    bool above = bottom - end.y < px(theme.chart) &&
                 p.y - vp->WorkPos.y > bottom - end.y;
    I::SetNextWindowPos({p.x, above ? p.y : end.y}, ImGuiCond_Appearing,
                        {0, above ? 1.f : 0.f});
    I::SetNextWindowSizeConstraints({width, 0}, {width, px(theme.chart * 2)});
  }
  auto query_id = I::GetID("query");
  popup("options", open, [&] {
    I::SetNextItemWidth(-FLT_MIN);
    std::string query;
    if (filter) {
      auto &text = queries_[query_id];
      if (I::IsWindowAppearing()) {
        text.clear();
        I::SetKeyboardFocusHere();
      }
      I::InputTextWithHint("##find", "Search…", &text);
      query = text;
    }
    for (size_t i = 0; i < items.size(); i++) {
      if (filter && !query.empty() &&
          std::search(items[i].begin(), items[i].end(), query.begin(),
                      query.end(), [](unsigned char a, unsigned char b) {
                        return std::tolower(a) == std::tolower(b);
                      }) == items[i].end())
        continue;
      I::PushID(int(i));
      bool on = checks ? (*checks)[i] : *sel == int(i);
      if (I::Selectable(items[i].c_str(), on,
                        ImGuiSelectableFlags_NoAutoClosePopups)) {
        if (checks)
          (*checks)[i] = !on;
        else {
          *sel = int(i);
          open = false;
        }
        changed = checks || !on;
      }
      I::PopID();
    }
  });
  st->SetBool(state, open);
  I::PopID();
  return changed;
}
bool Ui::dropdown(const char *s, const Items &i, int &n) {
  return choice(s, i, &n, nullptr, false);
}
bool Ui::searchable(const char *s, const Items &i, int &n) {
  return choice(s, i, &n, nullptr, true);
}
bool Ui::multi_select(const char *s, const Items &i, std::vector<bool> &v) {
  return choice(s, i, nullptr, &v, false);
}
bool Ui::radio(const char *s, int &n, int value) {
  if (mark(*this, s, n == value, true) && n != value) {
    n = value;
    return true;
  }
  return false;
}
bool Ui::input(const char *s, std::string &v) {
  label(s);
  I::PushID(s);
  bool c = I::InputText("##value", &v);
  I::PopID();
  return c;
}
bool Ui::number(const char *s, float &v) {
  label(s);
  I::PushID(s);
  bool c = I::InputFloat("##value", &v);
  I::PopID();
  return c;
}
bool Ui::multiline(const char *s, std::string &v, float h) {
  label(s);
  I::PushID(s);
  bool c = I::InputTextMultiline("##value", &v, {-FLT_MIN, px(h)});
  I::PopID();
  return c;
}
bool Ui::color(const char *s, ImVec4 &c) {
  return I::ColorEdit4(s, &c.x, ImGuiColorEditFlags_NoInputs);
}
bool Ui::search(const char *s, std::string &v) {
  I::PushID(s);
  bool c = I::InputTextWithHint("##search", s, &v);
  I::PopID();
  return c;
}
bool Ui::shortcut(const char *s, ImGuiKeyChord &chord) {
  I::PushID(s);
  auto id = I::GetID("listen");
  auto st = I::GetStateStorage();
  bool listen = st->GetBool(id);
  label(s);
  std::string name;
  for (auto [mod, text] : {std::pair{ImGuiMod_Ctrl, "Ctrl+"},
                           {ImGuiMod_Alt, "Alt+"},
                           {ImGuiMod_Shift, "Shift+"},
                           {ImGuiMod_Super, "Super+"}})
    if (chord & mod)
      name += text;
  name +=
      chord ? I::GetKeyName(ImGuiKey(chord & ~ImGuiMod_Mask_)) : "Unassigned";
  bool hit = button(listen ? "Press keys…" : name.c_str()), changed = false;
  if (listen && !hit) {
    if (I::IsKeyPressed(ImGuiKey_Escape) ||
        (!I::IsItemHovered() && I::IsMouseClicked(0)))
      listen = false;
    else
      for (int k = ImGuiKey_Tab; k <= ImGuiKey_AppForward; k++) {
        if (k >= ImGuiKey_LeftCtrl && k <= ImGuiKey_RightSuper)
          continue;
        if (I::IsKeyPressed(ImGuiKey(k), false)) {
          int next = k == ImGuiKey_Backspace ? 0 : I::GetIO().KeyMods | k;
          changed = chord != next;
          chord = next;
          listen = false;
          break;
        }
      }
  } else if (hit)
    listen = !listen;
  st->SetBool(id, listen);
  I::PopID();
  return changed;
}
} // namespace umber
