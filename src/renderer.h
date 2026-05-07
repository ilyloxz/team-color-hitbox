#pragma once

#include "minecraft.h"
#include <vector>

namespace renderer {

struct Config {
    bool enabled = true;
    float line_width = 2.0f;
    float opacity = 0.75f;
    bool through_walls = false;
    bool show_own_team = true;
    bool show_invisible = false;
    bool eye_line = true;
    bool filled = false;
    float fill_opacity = 0.2f;
};

extern Config config;

void render_hitboxes(const std::vector<PlayerData>& players, const CameraData& camera, float partial_ticks);

} // namespace renderer
