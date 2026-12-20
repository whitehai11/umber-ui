#pragma once
#include <imgui.h>
namespace umber {
struct Theme {
    ImVec4 canvas{18.0f/255, 19.0f/255, 23.0f/255, 1};
    ImVec4 panel{22.0f/255, 25.0f/255, 30.0f/255, 1};
    ImVec4 field{32.0f/255, 35.0f/255, 45.0f/255, 1};
    ImVec4 line{48.0f/255, 51.0f/255, 59.0f/255, 1};
    ImVec4 text{232.0f/255, 233.0f/255, 239.0f/255, 1};
    ImVec4 muted{160.0f/255, 163.0f/255, 175.0f/255, 1};
    ImVec4 accent{137.0f/255, 146.0f/255, 252.0f/255, 1};
    ImVec4 handle{249.0f/255, 250.0f/255, 255.0f/255, 1};
    ImVec4 hover{41.0f/255, 45.0f/255, 56.0f/255, 1};
    ImVec4 active{56.0f/255, 61.0f/255, 84.0f/255, 1};
    ImVec4 grid{37.0f/255, 40.0f/255, 49.0f/255, 1};
    ImVec4 sidebar{20.0f/255, 21.0f/255, 25.0f/255, 1};
    ImVec4 icon_idle{133.0f/255, 137.0f/255, 148.0f/255, 1};
    ImVec4 icon_active{209.0f/255, 213.0f/255, 255.0f/255, 1};
    ImVec4 accent_start{145.0f/255, 188.0f/255, 255.0f/255, 1};
    ImVec4 accent_end{121.0f/255, 96.0f/255, 239.0f/255, 1};
    float sidebar_width = 96.0f;
    float nav_icon = 42.0f;
    float strip_height = 12.0f;
    float body = 16.0f;
    float small = 11.0f;
    float title = 17.0f;
    float unit = 4.0f;
    float gap = 6.0f;
    float pad = 14.0f;
    float height = 26.0f;
    float icon = 20.0f;
    float radius = 4.0f;
    float panel_radius = 7.0f;
    float border = 1.0f;
    float track = 4.0f;
    bool show_slider_handle = false;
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
