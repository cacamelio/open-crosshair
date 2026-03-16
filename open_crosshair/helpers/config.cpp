#include "config.h"
#include "../dependencies/nlohmann/json.hpp"
#include <filesystem>
#include <fstream>
#include <shlobj.h>

using json = nlohmann::json;
namespace fs = std::filesystem;

namespace config_system 
{

    namespace 
    {
        fs::path config_path;
        std::vector<std::string> available_configs;
        std::string current_config = "";

        template<typename T>
        void LoadSafe(const json& j, const std::string& key, T& target) 
        {
            if (j.contains(key) && !j[key].is_null()) 
            {
                target = j[key].get<T>();
            }
        }

        template<typename T, size_t N>
        void LoadSafeArray(const json& j, const std::string& key, T(&target)[N]) 
        {
            if (j.contains(key) && j[key].is_array() && j[key].size() == N) 
            {
                for (size_t i = 0; i < N; ++i) 
                {
                    target[i] = j[key][i].get<T>();
                }
            }
        }

        fs::path GetConfigDirectory() 
        {
            PWSTR path = nullptr;
            if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Documents, 0, NULL, &path))) 
            {
                fs::path documentsPath = path;
                CoTaskMemFree(path);
                return documentsPath / "open crosshair";
            }
            return fs::current_path() / "open crosshair"; 
        }
    }

    bool Initialize() {
        config_path = GetConfigDirectory();
        try 
        {
            if (!fs::exists(config_path)) 
            {
                fs::create_directories(config_path);
            }
            Refresh();
            return true;
        }
        catch (const fs::filesystem_error&) 
        {
            return false;
        }
    }

    void Refresh() 
    {
        available_configs.clear();
        try {
            if (fs::exists(config_path)) 
            {
                for (const auto& entry : fs::directory_iterator(config_path)) {
                    if (entry.is_regular_file() && entry.path().extension() == ".json") 
                    {
                        available_configs.push_back(entry.path().stem().string());
                    }
                }
            }
        }
        catch (const fs::filesystem_error&) {}
    }

    bool Save(const std::string& config_name) 
    {
        if (config_name.empty()) return false;

        fs::path file_path = config_path / (config_name + ".json");
        json j;

        //j["show_menu"] = cfg.show_menu;
        j["length"] = cfg.length;
        j["thickness"] = cfg.thickness;
        j["gap"] = cfg.gap;
        j["center_dot"] = cfg.center_dot;
        j["dot_squared"] = cfg.dot_squared;
        j["dot_size"] = cfg.dot_size;
        j["t_shape"] = cfg.t_shape;
        j["draw_ring"] = cfg.draw_ring;
        j["ring_radius"] = cfg.ring_radius;
        j["ring_thickness"] = cfg.ring_thickness;
        j["color"] = { cfg.color[0], cfg.color[1], cfg.color[2], cfg.color[3] };
        j["outline"] = cfg.outline;
        j["outlineColor"] = { cfg.outlineColor[0], cfg.outlineColor[1], cfg.outlineColor[2], cfg.outlineColor[3] };
        j["outlineThickness"] = cfg.outlineThickness;

        try 
        {
            std::ofstream file(file_path);
            if (file.is_open()) {
                file << j.dump(4);
                current_config = config_name;
                Refresh();
                return true;
            }
        }
        catch (...) {}
        return false;
    }

    bool Load(const std::string& config_name) 
    {
        fs::path file_path = config_path / (config_name + ".json");
        if (!fs::exists(file_path)) return false;

        try 
        {
            std::ifstream file(file_path);
            json j;
            file >> j;

            //LoadSafe(j, "show_menu", cfg.show_menu);
            LoadSafe(j, "length", cfg.length);
            LoadSafe(j, "thickness", cfg.thickness);
            LoadSafe(j, "gap", cfg.gap);
            LoadSafe(j, "center_dot", cfg.center_dot);
            LoadSafe(j, "dot_squared", cfg.dot_squared);
            LoadSafe(j, "dot_size", cfg.dot_size);
            LoadSafe(j, "t_shape", cfg.t_shape);
            LoadSafe(j, "draw_ring", cfg.draw_ring);
            LoadSafe(j, "ring_radius", cfg.ring_radius);
            LoadSafe(j, "ring_thickness", cfg.ring_thickness);
            LoadSafeArray(j, "color", cfg.color);
            LoadSafe(j, "outline", cfg.outline);
            LoadSafeArray(j, "outlineColor", cfg.outlineColor);
            LoadSafe(j, "outlineThickness", cfg.outlineThickness);

            current_config = config_name;
            return true;
        }
        catch (...) 
        {
            return false;
        }
    }

    void Delete(const std::string& config_name) 
    {
        fs::path file_path = config_path / (config_name + ".json");
        if (fs::exists(file_path)) {
            fs::remove(file_path);
            if (current_config == config_name) {
                current_config = "";
            }
            Refresh();
        }
    }

    const std::vector<std::string>& GetAvailableConfigs() 
    {
        return available_configs;
    }

    const std::string& GetCurrentConfigName() 
    {
        return current_config;
    }
}