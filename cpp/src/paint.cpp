#include "paint.hpp"
#include <algorithm>
#include <cmath>

namespace umber::detail {
void handle(ImDrawList &draw, ImVec2 center, float radius, ImU32 color) {
  if (radius <= 0 || !(color & IM_COL32_A_MASK))
    return;
  const auto dpi = ImGui::GetIO().DisplayFramebufferScale;
  const float fringe = 1.35f / std::max(1.f, std::min(dpi.x, dpi.y));
  const float inner = std::max(0.f, radius - fringe / 2),
              outer = radius + fringe / 2;
  const int count = std::clamp(int(std::ceil(outer * 4)), 24, 96);
  const auto uv = ImGui::GetFontTexUvWhitePixel();
  draw.PrimReserve(count * 9, 1 + 2 * count);
  const auto base = draw._VtxCurrentIdx;
  draw.PrimWriteVtx(center, uv, color);
  for (int i = 0; i < count; ++i) {
    const double angle = 6.283185307179586 * i / count;
    float x = float(std::cos(angle)), y = float(std::sin(angle));
    draw.PrimWriteVtx({center.x + x * inner, center.y + y * inner}, uv, color);
    draw.PrimWriteVtx({center.x + x * outer, center.y + y * outer}, uv,
                      color & ~IM_COL32_A_MASK);
  }
  for (int i = 0; i < count; ++i) {
    const auto a = base + 1 + 2 * i, b = base + 1 + 2 * ((i + 1) % count);
    for (auto index : {base, a, b, a, a + 1, b + 1, a, b + 1, b})
      draw.PrimWriteIdx(ImDrawIdx(index));
  }
}
}
