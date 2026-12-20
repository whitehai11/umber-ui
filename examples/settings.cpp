#include <umber/ui.hpp>
struct Settings {
  bool snapping = true;
  float spacing = 12;
  int units = 0;
};
void draw_settings(umber::Ui &ui, Settings &state, const umber::Body &save) {
  ui.begin_frame();
  ui.window("Document settings", {420, 290}, [&] {
    ui.header("Document", "Settings");
    ui.section("Canvas", [&] {
      ui.checkbox("Snap to grid", state.snapping);
      ui.slider("Spacing", state.spacing, 1, 64);
      ui.dropdown("Units", {"Points", "Millimeters"}, state.units);
    });
    if (ui.button("Save"))
      save();
  });
}

int main() {
  ImGui::CreateContext();
  auto &io = ImGui::GetIO();
  io.DisplaySize = {640, 480};
  io.IniFilename = nullptr;
  unsigned char *pixels;
  int width, height;
  io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);
  umber::Ui kit;
  Settings settings;
  for (int frame = 0; frame < 2; ++frame) {
    ImGui::NewFrame();
    draw_settings(kit, settings, [] {});
    ImGui::Render();
  }
  bool submitted = ImGui::GetDrawData()->TotalVtxCount > 0;
  ImGui::DestroyContext();
  return submitted ? 0 : 1;
}
