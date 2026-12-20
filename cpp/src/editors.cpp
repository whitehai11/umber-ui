#include "paint.hpp"
#include <algorithm>
#include <cmath>
#include <umber/ui.hpp>

namespace umber {
namespace I = ImGui;
namespace {
struct Canvas {
  ImVec2 p;
  float w, h;
  ImDrawList *draw;
  ImVec2 point(float x, float y) const {
    return {p.x + x * w, p.y + (1 - y) * h};
  }
};
Canvas canvas(Ui &ui, const char *id, float height, bool grid) {
  auto &t = ui.theme;
  auto p = I::GetCursorScreenPos();
  ImVec2 size{std::max(1.f, I::GetContentRegionAvail().x), ui.px(height)};
  I::InvisibleButton(id, size, ImGuiButtonFlags_EnableNav);
  auto d = I::GetWindowDrawList();
  ImVec2 end{p.x + size.x, p.y + size.y};
  d->AddRectFilled(p, end, I::GetColorU32(t.canvas), ui.px(t.radius));
  d->AddRect(p, end, I::GetColorU32(t.line), ui.px(t.radius), 0,
             ui.px(t.border));
  float inset = ui.px(t.knob + t.border);
  Canvas c{{p.x + inset, p.y + inset},
           std::max(1.f, size.x - 2 * inset),
           std::max(1.f, size.y - 2 * inset),
           d};
  if (grid) {
    for (int i = 1; i < 4; i++)
      d->AddLine(c.point(i / 4.f, 0), c.point(i / 4.f, 1),
                 I::GetColorU32(t.grid));
    d->AddLine(c.point(0, .5f), c.point(1, .5f), I::GetColorU32(t.grid));
  }
  return c;
}
float spline(const Curve &v, float u) {
  float p = u * 3;
  int i = std::min(2, int(p));
  float t = p - i;
  float a = v[std::max(0, i - 1)], b = v[i], c = v[i + 1],
        d = v[std::min(3, i + 2)];
  return std::clamp(.5f * ((2 * b) + (-a + c) * t +
                           (2 * a - 5 * b + 4 * c - d) * t * t +
                           (-a + 3 * b - 3 * c + d) * t * t * t),
                    0.f, 1.f);
}
} // namespace
bool Ui::curve(const char *s, Curve &v) {
  label(s);
  I::PushID(s);
  auto c = canvas(*this, "curve", theme.chart, true);
  auto st = I::GetStateStorage();
  auto id = I::GetID("point");
  int n = st->GetInt(id, 1);
  auto m = I::GetIO().MousePos;
  if (I::IsItemClicked())
    n = std::clamp(int(std::round(3 * (m.x - c.p.x) / c.w)), 0, 3);
  if (I::IsItemFocused()) {
    if (I::IsKeyPressed(ImGuiKey_LeftArrow))
      n = std::max(0, n - 1);
    if (I::IsKeyPressed(ImGuiKey_RightArrow))
      n = std::min(3, n + 1);
  }
  st->SetInt(id, n);
  float old = v[n];
  if (I::IsItemActive() && I::IsMouseDown(0))
    v[n] = 1 - (m.y - c.p.y) / c.h;
  if (I::IsItemFocused())
    v[n] += .01f * (int(I::IsKeyPressed(ImGuiKey_UpArrow)) -
                    int(I::IsKeyPressed(ImGuiKey_DownArrow)));
  v[n] = std::clamp(v[n], 0.f, 1.f);
  Curve displayed;
  for (int i = 0; i < 4; i++) {
    I::PushID(i);
    displayed[i] = animate(I::GetID("ordinate"), v[i], theme.active_ms);
    I::PopID();
  }
  int samples = std::clamp(int(std::ceil(c.w / px(theme.unit))), 32, 512);
  for (int i = 0; i <= samples; i++) {
    float u = float(i) / samples;
    c.draw->PathLineTo(c.point(u, spline(displayed, u)));
  }
  c.draw->PathStroke(I::GetColorU32(theme.accent), ImDrawFlags_None,
                     px(theme.border * 1.6f));
  for (int i = 0; i < 4; i++)
    detail::handle(*c.draw, c.point(i / 3.f, displayed[i]), px(theme.knob),
                   I::GetColorU32(i == n && I::IsItemFocused() ? theme.accent
                                                               : theme.handle));
  I::PopID();
  return old != v[n];
}
bool Ui::gradient(const char *s, Ramp &stops) {
  I::PushID(s);
  label(s);
  bool changed = false;
  if (stops.size() < 2) {
    stops = {{0, theme.canvas}, {1, theme.accent}};
    changed = true;
  }
  for (auto &stop : stops) {
    float at = std::isfinite(stop.at) ? std::clamp(stop.at, 0.f, 1.f) : 0.f;
    if (stop.at != at) {
      stop.at = at;
      changed = true;
    }
  }
  auto by_position = [](const Stop &a, const Stop &b) { return a.at < b.at; };
  if (!std::is_sorted(stops.begin(), stops.end(), by_position)) {
    std::stable_sort(stops.begin(), stops.end(), by_position);
    changed = true;
  }
  changed |= stops.front().at != 0 || stops.back().at != 1;
  stops.front().at = 0;
  stops.back().at = 1;
  auto c = canvas(*this, "ramp", theme.height, false);
  auto st = I::GetStateStorage();
  auto key = I::GetID("selected");
  int n = std::clamp(st->GetInt(key), 0, int(stops.size() - 1));
  float u = std::clamp((I::GetIO().MousePos.x - c.p.x) / c.w, 0.f, 1.f);
  if (I::IsItemClicked()) {
    for (size_t i = 0; i < stops.size(); i++)
      if (std::abs(stops[i].at - u) < std::abs(stops[n].at - u))
        n = int(i);
  }
  if (I::IsItemFocused()) {
    if (I::IsKeyPressed(ImGuiKey_LeftArrow))
      n = std::max(0, n - 1);
    if (I::IsKeyPressed(ImGuiKey_RightArrow))
      n = std::min(int(stops.size() - 1), n + 1);
  }
  if (n > 0 && n + 1 < int(stops.size()) && I::IsItemActive() &&
      I::IsMouseDown(0)) {
    float next = std::clamp(u, stops[n - 1].at, stops[n + 1].at);
    changed |= next != stops[n].at;
    stops[n].at = next;
  }
  for (size_t i = 1; i < stops.size(); i++) {
    auto a = I::GetColorU32(stops[i - 1].color),
         b = I::GetColorU32(stops[i].color);
    c.draw->AddRectFilledMultiColor(c.point(stops[i - 1].at, 1),
                                    c.point(stops[i].at, 0), a, b, b, a);
  }
  for (size_t i = 0; i < stops.size(); i++)
    c.draw->AddCircleFilled(
        c.point(stops[i].at, 0), px(theme.knob),
        I::GetColorU32(i == size_t(n) ? theme.handle : theme.muted));
  changed |= color("Stop", stops[n].color);
  I::SameLine();
  if (button("+")) {
    int j = std::min(n, int(stops.size()) - 2);
    auto a = stops[j], b = stops[j + 1];
    n = j + 1;
    stops.insert(stops.begin() + n,
                 {(a.at + b.at) / 2, mix(a.color, b.color, .5f)});
    changed = true;
  }
  I::SameLine();
  disabled(n == 0 || n + 1 == int(stops.size()), [&] {
    if (button("−")) {
      stops.erase(stops.begin() + n--);
      changed = true;
    }
  });
  if (n > 0 && n + 1 < int(stops.size()))
    changed |=
        slider("Position", stops[n].at, stops[n - 1].at, stops[n + 1].at);
  st->SetInt(key, n);
  I::PopID();
  return changed;
}
void Ui::plot(const char *s, const std::vector<float> &values) {
  label(s);
  I::PushID(s);
  auto c = canvas(*this, "plot", theme.chart, true);
  if (values.size() > 1) {
    for (size_t i = 0; i < values.size(); i++)
      c.draw->PathLineTo(c.point(float(i) / (values.size() - 1),
                                 std::clamp(values[i], 0.f, 1.f)));
    c.draw->PathStroke(I::GetColorU32(theme.accent), ImDrawFlags_None,
                       px(theme.border * 1.6f));
  }
  I::PopID();
}
void Ui::progress(const char *s, float f) {
  label(s);
  float w = std::max(1.f, I::GetContentRegionAvail().x), h = px(theme.track);
  auto p = I::GetCursorScreenPos();
  auto d = I::GetWindowDrawList();
  f = animate(I::GetID(s), std::clamp(f, 0.f, 1.f), theme.transition_ms);
  d->AddRectFilled(p, {p.x + w, p.y + h}, I::GetColorU32(theme.line));
  d->AddRectFilled(p, {p.x + w * f, p.y + h}, I::GetColorU32(theme.accent));
  I::Dummy({w, h});
}
void Ui::table(const char *id, const Items &headers,
               const std::vector<Items> &rows) {
  if (headers.empty() || headers.size() > 64)
    return;
  if (I::BeginTable(id, int(headers.size()),
                    ImGuiTableFlags_BordersInnerH |
                        ImGuiTableFlags_SizingStretchSame)) {
    for (auto &h : headers)
      I::TableSetupColumn(h.c_str());
    I::TableHeadersRow();
    for (auto &row : rows) {
      I::TableNextRow();
      for (size_t i = 0; i < std::min(headers.size(), row.size()); i++) {
        I::TableSetColumnIndex(int(i));
        label(row[i].c_str());
      }
    }
    I::EndTable();
  }
}
bool Ui::list_box(const char *s, const Items &items, int &selected, float h) {
  label(s);
  bool changed = false;
  child(s, h, [&] {
    for (size_t i = 0; i < items.size(); i++) {
      I::PushID(int(i));
      if (I::Selectable(items[i].c_str(), selected == int(i))) {
        changed = selected != int(i);
        selected = int(i);
      }
      I::PopID();
    }
  });
  return changed;
}
void Ui::tooltip(const char *s) {
  if (I::IsItemHovered(ImGuiHoveredFlags_DelayShort) ||
      (I::GetIO().NavVisible && I::IsItemFocused()))
    I::SetTooltip("%s", s);
}
void Ui::context(const char *id, Body b) {
  if (I::BeginPopupContextItem(id)) {
    b();
    I::EndPopup();
  }
}
static void overlay(Ui &ui, const char *id, bool &open, Body b, bool modal) {
  I::PushID(id);
  auto storage = I::GetStateStorage();
  auto latch = I::GetID("visible");
  if (open && !storage->GetBool(latch))
    I::OpenPopup(id);
  float t = ui.animate(I::GetID("fade"), open ? 1 : 0, ui.theme.transition_ms);
  bool began =
      modal ? I::BeginPopupModal(id, nullptr, ImGuiWindowFlags_AlwaysAutoResize)
            : I::BeginPopup(id);
  if (began) {
    I::PushStyleVar(ImGuiStyleVar_Alpha, I::GetStyle().Alpha * (.3f + .7f * t));
    ui.disabled(!open, b);
    I::PopStyleVar();
    if (!open && t == 0)
      I::CloseCurrentPopup();
    I::EndPopup();
  } else if (storage->GetBool(latch))
    open = false;
  storage->SetBool(latch, open);
  I::PopID();
}
void Ui::popup(const char *id, bool &open, Body b) {
  overlay(*this, id, open, b, false);
}
void Ui::modal(const char *id, bool &open, Body b) {
  overlay(*this, id, open, b, true);
}
void Ui::notify(const char *s, float seconds) {
  notice_ = s;
  notice_end_ = I::GetTime() + seconds;
}
void Ui::notifications() {
  if (notice_.empty() || I::GetTime() >= notice_end_)
    return;
  auto vp = I::GetMainViewport();
  float pad = px(theme.pad);
  I::SetNextWindowPos({vp->WorkPos.x + vp->WorkSize.x - pad,
                       vp->WorkPos.y + vp->WorkSize.y - pad},
                      0, {1, 1});
  I::SetNextWindowBgAlpha(
      std::min(1.0, (notice_end_ - I::GetTime()) * 1000 /
                        std::max(1.f, theme.transition_ms)));
  if (I::Begin(
          "##umber-notice", nullptr,
          ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize |
              ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoSavedSettings))
    label(notice_.c_str());
  I::End();
}
} // namespace umber
