#pragma once
#include <string>
#include <vector>

struct crosshair_config {
    bool show_menu = true;
    bool is_running = true;

    float length = 12.0f;
    float thickness = 2.0f;
    float gap = 5.0f;

    bool center_dot = true;
    bool dot_squared = false;
    float dot_size = 2.0f;
    bool t_shape = false;

    bool draw_ring = false;
    float ring_radius = 15.0f;
    float ring_thickness = 2.0f;

    float color[4] = { 0.0f, 1.0f, 0.0f, 1.0f };
    bool outline = true;
    float outlineColor[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
    float outlineThickness = 1.0f;
};

extern crosshair_config cfg;

namespace config_system 
{
    bool Initialize();
    bool Save(const std::string& config_name);
    bool Load(const std::string& config_name);
    void Delete(const std::string& config_name);
    void Refresh();

    const std::vector<std::string>& GetAvailableConfigs();
    const std::string& GetCurrentConfigName();
}