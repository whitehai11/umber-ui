#include <SDL.h>
#include <cmath>
#include <imgui_impl_sdl2.h>
#include <imgui_impl_sdlrenderer2.h>
#include <iostream>
#include <umber/ui.hpp>

using namespace umber;
struct Gallery {
  Ui k;
  int page = 0, mode = 1, preset = 0, samples = 24, item = 0, sub = 0, nav = 0,
      radio = 0;
  bool finder = false, enabled = true, grid = true, locked = false,
       fold = false, pop = false, dialog = false, palette = false,
       panel = false;
  float duration = .68f, lo = .16f, hi = .82f, number = 12;
  Curve envelope{.18f, .76f, .63f, .24f};
  Ramp ramp;
  ImVec4 ink{.71f, .75f, .84f, 1};
  std::string name = "Study 01", notes = "Review the transition.", query;
  std::vector<bool> flags{true, false, true};
  ImGuiKeyChord key = ImGuiMod_Ctrl | ImGuiKey_K;
  Items presets{"Soft rise", "Linear", "Ease out", "Step"},
      modes{"Once", "Loop", "Mirror"};
  void motion() {
    k.dropdown("Preset", presets, preset);
    k.columns("motion",
              {[&] {
                 k.section("Playback", [&] {
                   k.segmented("cycle", modes, mode);
                   k.toggle("Live preview", enabled);
                 });
                 k.section("Timing", [&] {
                   k.slider("Duration", duration, 0, 1);
                   k.slider_int("Samples", samples, 2, 64);
                   k.range("Work interval", lo, hi, 0, 1);
                 });
                 k.section("Display", [&] {
                   k.checkbox("Show guides", grid);
                   k.disabled(true,
                              [&] { k.checkbox("Lock to source", locked); });
                 });
               },
               [&] {
                 k.section("Envelope", [&] {
                   k.curve("Response", envelope);
                   k.plot("Sample trace", signal());
                 });
                 k.section("Color ramp", [&] { k.gradient("Stops", ramp); });
               }});
  }
  std::vector<float> signal() {
    std::vector<float> v(65);
    for (int i = 0; i < 65; i++) {
      float x = i / 64.f;
      v[i] = .46f + .29f * std::sin(x * 10.f - .7f) + .09f * std::sin(x * 22.f);
    }
    return v;
  }
  void fields() {
    k.columns("fields",
              {[&] {
                 k.section("Text", [&] {
                   k.input("Name", name);
                   k.multiline("Notes", notes);
                   k.search("Filter presets", query);
                 });
                 k.section("Bindings", [&] {
                   k.number("Offset", number);
                   k.shortcut("Shortcut", key);
                   k.color("Ink", ink);
                 });
               },
               [&] {
                 k.section("Selection", [&] {
                   k.searchable("Find preset", presets, preset);
                   k.multi_select("Channels", {"Position", "Scale", "Opacity"},
                                  flags);
                   k.horizontal("direction",
                                {[&] { k.radio("Forward", radio, 0); },
                                 [&] { k.radio("Reverse", radio, 1); }});
                 });
                 k.section("Library", [&] {
                   Items matches;
                   for (auto &x : presets)
                     if (x.find(query) != std::string::npos)
                       matches.push_back(x);
                   k.list_box("Presets", matches, item);
                 });
               }});
  }
  void layouts() {
    k.columns(
        "layouts",
        {[&] {
           k.section("Navigation", [&] {
             k.nav_group("Views", [&] {
               k.icon_tabs("icons",
                           {{"Overview", "="}, {"Add", "+"}, {"Details", "…"}},
                           nav);
             });
             k.subtabs("sub", {"Local", "Shared"}, sub);
           });
           k.panel("nested", [&] {
             k.group("a", [&] {
               k.vertical("b", [&] {
                 k.label("Nested layout");
                 k.spacer(4);
                 k.muted("Group inside a panel");
               });
             });
           });
           k.collapsible("Details", fold, [&] {
             k.label("Expanded content");
             k.button("Action");
           });
         },
         [&] {
           k.section("Data", [&] {
             k.table("assets", {"Asset", "Kind"},
                     {{"Sequence", "Motion"}, {"Swatches", "Color"}});
             k.progress("Indexed", .72f);
           });
           k.resizable("shelf", 112, [&] {
             k.muted("Resizable shelf");
             k.grid("grid", 2,
                    {[&] { k.label("North"); }, [&] { k.label("East"); },
                     [&] { k.label("South"); }, [&] { k.label("West"); }});
           });
           k.scroll("archive", 76, [&] {
             for (auto &s : presets)
               k.label(s.c_str());
           });
         }});
  }
  void overlays() {
    k.columns("overlays",
              {[&] {
                 k.section("Actions", [&] {
                   if (k.button("Open popup"))
                     pop = true;
                   k.popup("Options", pop, [&] {
                     k.label("View options");
                     if (k.button("Done"))
                       pop = false;
                   });
                   if (k.button("Open dialog"))
                     dialog = true;
                   k.button("Context actions");
                   k.context("context", [&] {
                     if (k.button("Notify")) {
                       k.notify("Selection updated");
                       ImGui::CloseCurrentPopup();
                     }
                   });
                   k.tooltip("Right-click for actions");
                   if (k.icon_button("Notify", "+"))
                     k.notify("Selection updated");
                 });
                 k.section("Appearance", [&] {
                   k.color("Accent", k.theme.accent);
                   if (k.button("Reset theme"))
                     k.theme = Theme{};
                 });
               },
               [&] {
                 k.section("Panels", [&] {
                   if (k.button("Floating palette"))
                     palette = true;
                   if (k.button("Draggable notes"))
                     panel = true;
                 });
                 k.section("States", [&] {
                   k.button("Interactive");
                   k.disabled(true, [&] { k.button("Unavailable"); });
                   k.custom("extension",
                            [&] { k.progress("Custom composition", .35f); });
                 });
               }});
  }
  void frame() {
    k.begin_frame();
    k.surface("Workbench", [&] {
      k.accent_strip(-1, true);
      k.header("Atelier", "");
      k.sidebar("gallery",
                {{"Motion", icons::motion},
                 {"Fields", icons::controls},
                 {"Layout", icons::grid},
                 {"Overlays", icons::layers}},
                page, [&] {
                  if (page == 0)
                    motion();
                  else if (page == 1)
                    fields();
                  else if (page == 2)
                    layouts();
                  else
                    overlays();
                });
      if (k.status_bar("Umber UI", "/  Dear ImGui", true))
        finder = true;
      k.floating("Find a page", finder, {280, 200}, [&] {
        int result = -1;
        if (k.searchable("Page", {"Motion", "Fields", "Layout", "Overlays"},
                         result)) {
          page = result;
          finder = false;
        }
      });
      k.modal("Review changes", dialog, [&] {
        k.label("Apply these presentation settings?");
        if (k.button("Apply")) {
          dialog = false;
          k.notify("Settings applied");
        }
        ImGui::SameLine();
        if (k.button("Cancel"))
          dialog = false;
      });
    });
    k.floating("Palette", palette, {260, 140}, [&] { k.color("Ink", ink); });
    k.draggable("Notes", panel, {280, 180},
                [&] { k.multiline("Draft", notes); });
    k.notifications();
  }
};
int main(int argc, char **argv) {
  SDL_SetMainReady();
  if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0) {
    std::cerr << SDL_GetError();
    return 1;
  }
  int width = argc > 3 ? std::max(280, std::stoi(argv[3])) : 1040;
  auto win = SDL_CreateWindow("Umber / Dear ImGui", SDL_WINDOWPOS_CENTERED,
                              SDL_WINDOWPOS_CENTERED, width, 750,
                              SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
  if (!win) {
    std::cerr << SDL_GetError();
    return 1;
  }
  auto renderer = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED);
  if (!renderer)
    renderer = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
  if (!renderer) {
    std::cerr << SDL_GetError();
    return 1;
  }
  ImGui::CreateContext();
  Gallery g;
  g.k.fonts = load_fonts(UMBER_FONT_DIR, g.k.theme);
  ImGui::GetIO().IniFilename = nullptr;
  ImGui_ImplSDL2_InitForSDLRenderer(win, renderer);
  ImGui_ImplSDLRenderer2_Init(renderer);
  bool running = true;
  int frame = 0;
  std::string capture = argc > 1 ? argv[1] : "";
  if (argc > 2)
    g.page = std::stoi(argv[2]);
  while (running) {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
      ImGui_ImplSDL2_ProcessEvent(&event);
      if (event.type == SDL_QUIT)
        running = false;
    }
    ImGui_ImplSDLRenderer2_NewFrame();
    ImGui_ImplSDL2_NewFrame();
    ImGui::NewFrame();
    g.frame();
    ImGui::Render();
    SDL_SetRenderDrawColor(renderer, 16, 17, 18, 255);
    SDL_RenderClear(renderer);
    ImGui_ImplSDLRenderer2_RenderDrawData(ImGui::GetDrawData(), renderer);
    if (!capture.empty() && ++frame == 12) {
      int w, h;
      SDL_GetRendererOutputSize(renderer, &w, &h);
      auto surface =
          SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_ARGB8888);
      if (!surface ||
          SDL_RenderReadPixels(renderer, nullptr, surface->format->format,
                               surface->pixels, surface->pitch) ||
          SDL_SaveBMP(surface, capture.c_str())) {
        std::cerr << SDL_GetError();
        return 2;
      }
      SDL_FreeSurface(surface);
      running = false;
    }
    SDL_RenderPresent(renderer);
    SDL_Delay(16);
  }
  ImGui_ImplSDLRenderer2_Shutdown();
  ImGui_ImplSDL2_Shutdown();
  ImGui::DestroyContext();
  SDL_DestroyRenderer(renderer);
  SDL_DestroyWindow(win);
  SDL_Quit();
}
