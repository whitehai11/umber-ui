#pragma once
#include <imgui.h>
namespace umber {
struct Theme {
    ImVec4 canvas{16.0f/255, 17.0f/255, 18.0f/255, 1};
    ImVec4 panel{23.0f/255, 24.0f/255, 25.0f/255, 1};
    ImVec4 field{28.0f/255, 29.0f/255, 31.0f/255, 1};
    ImVec4 line{48.0f/255, 49.0f/255, 52.0f/255, 1};
    ImVec4 text{215.0f/255, 216.0f/255, 219.0f/255, 1};
    ImVec4 muted{151.0f/255, 153.0f/255, 159.0f/255, 1};
    ImVec4 accent{182.0f/255, 191.0f/255, 213.0f/255, 1};
    ImVec4 handle{230.0f/255, 232.0f/255, 237.0f/255, 1};
    ImVec4 hover{40.0f/255, 42.0f/255, 45.0f/255, 1};
    ImVec4 active{57.0f/255, 60.0f/255, 66.0f/255, 1};
    ImVec4 grid{38.0f/255, 39.0f/255, 42.0f/255, 1};
    float body = 13.0f;
    float small = 11.0f;
    float title = 15.0f;
    float unit = 4.0f;
    float gap = 8.0f;
    float pad = 10.0f;
    float height = 24.0f;
    float icon = 14.0f;
    float radius = 4.0f;
    float panel_radius = 7.0f;
    float border = 1.0f;
    float track = 3.0f;
    float knob = 4.5f;
    float scrollbar = 5.0f;
    float chart = 92.0f;
    float column_min = 240.0f;
    float disabled_opacity = 0.45f;
    float hover_ms = 90.0f;
    float active_ms = 80.0f;
    float transition_ms = 120.0f;
};
}
