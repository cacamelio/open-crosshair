#include "dependencies/imgui/imgui.h"
#include "dependencies/imgui/imgui_impl_win32.h"
#include "dependencies/imgui/imgui_impl_dx11.h"
#include "helpers/config.h"
#include "helpers/overlay_system.h"
#include "helpers/crosshair_UI.h"

crosshair_config cfg;

void RenderCrosshair() 
{
    ImDrawList* drawList = ImGui::GetBackgroundDrawList();

    HMONITOR monitor = MonitorFromWindow(g_hwnd, MONITOR_DEFAULTTONEAREST);
    MONITORINFO info = { sizeof(MONITORINFO) };
    GetMonitorInfo(monitor, &info);

    ImVec2 center = ImVec2(info.rcMonitor.left + (info.rcMonitor.right - info.rcMonitor.left) * 0.5f, info.rcMonitor.top + (info.rcMonitor.bottom - info.rcMonitor.top) * 0.5f);

    ImU32 crossColor = ImGui::ColorConvertFloat4ToU32(ImVec4(cfg.color[0], cfg.color[1], cfg.color[2], cfg.color[3]));
    ImU32 outColor = ImGui::ColorConvertFloat4ToU32(ImVec4(cfg.outlineColor[0], cfg.outlineColor[1], cfg.outlineColor[2], cfg.outlineColor[3]));

    auto DrawRect = [&](ImVec2 pMin, ImVec2 pMax) {
        if (cfg.outline) drawList->AddRectFilled(ImVec2(pMin.x - cfg.outlineThickness, pMin.y - cfg.outlineThickness), ImVec2(pMax.x + cfg.outlineThickness, pMax.y + cfg.outlineThickness), outColor);
        drawList->AddRectFilled(pMin, pMax, crossColor);
        };

    if (cfg.draw_ring) 
    {
        if (cfg.outline) 
        {
            drawList->AddCircle(center, cfg.ring_radius, outColor, 64, cfg.ring_thickness + (cfg.outlineThickness * 2.0f));
        }
        drawList->AddCircle(center, cfg.ring_radius, crossColor, 64, cfg.ring_thickness);
    }

    if (cfg.center_dot) 
    {
        if (cfg.dot_squared) {
            ImVec2 dotMin = ImVec2(center.x - cfg.dot_size, center.y - cfg.dot_size);
            ImVec2 dotMax = ImVec2(center.x + cfg.dot_size, center.y + cfg.dot_size);
            DrawRect(dotMin, dotMax);
        }
        else {
            if (cfg.outline) drawList->AddCircleFilled(center, cfg.dot_size + cfg.outlineThickness, outColor);
            drawList->AddCircleFilled(center, cfg.dot_size, crossColor);
        }
    }

    DrawRect(ImVec2(center.x - cfg.gap - cfg.length, center.y - (cfg.thickness / 2)), ImVec2(center.x - cfg.gap, center.y + (cfg.thickness / 2))); // Left
    DrawRect(ImVec2(center.x + cfg.gap, center.y - (cfg.thickness / 2)), ImVec2(center.x + cfg.gap + cfg.length, center.y + (cfg.thickness / 2))); // Right
    DrawRect(ImVec2(center.x - (cfg.thickness / 2), center.y + cfg.gap), ImVec2(center.x + (cfg.thickness / 2), center.y + cfg.gap + cfg.length)); // Bottom

    if (!cfg.t_shape) 
    {
        DrawRect(ImVec2(center.x - (cfg.thickness / 2), center.y - cfg.gap - cfg.length), ImVec2(center.x + (cfg.thickness / 2), center.y - cfg.gap)); // Top
    }
}

void RenderMenu() 
{
    if (!cfg.show_menu) return;

    ImGui::SetNextWindowPos(ImVec2(50, 50), ImGuiCond_FirstUseEver);

    ImGui::Begin("open crosshair", /*&cfg.show_menu*/nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoCollapse);

    if (ImGui::BeginTabBar("##tabs")) 
    {

        //main tab
        if (ImGui::BeginTabItem("main")) 
        {
            ImGui::TextColored(ImVec4(1, 1, 0, 1), "HOTKEY: Press [INSERT] to toggle Edit Mode");
            ImGui::Separator();

            ImGui::Text("Core Lines");
            ImGui::ColorEdit4("Color", cfg.color, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_AlphaBar);
            ImGui::SliderFloat("Length", &cfg.length, 1.0f, 50.0f, "%.1f");
            ImGui::SliderFloat("Thickness", &cfg.thickness, 1.0f, 20.0f, "%.1f");
            ImGui::SliderFloat("Gap", &cfg.gap, 0.0f, 50.0f, "%.1f");

            ImGui::Separator();
            ImGui::Text("Center Geometry");
            ImGui::Checkbox("Center Dot", &cfg.center_dot);
            if (cfg.center_dot) 
            {
                ImGui::Checkbox("Square Dot", &cfg.dot_squared);
                ImGui::SliderFloat("Dot Size", &cfg.dot_size, 1.0f, 10.0f, "%.1f");
            }
            ImGui::Checkbox("T-Shape", &cfg.t_shape);

            ImGui::Separator();
            ImGui::Text("Outer Geometry");
            ImGui::Checkbox("Draw Ring", &cfg.draw_ring);
            if (cfg.draw_ring) 
            {
                ImGui::SliderFloat("Ring Radius", &cfg.ring_radius, 5.0f, 100.0f, "%.1f");
                ImGui::SliderFloat("Ring Thickness", &cfg.ring_thickness, 1.0f, 10.0f, "%.1f");
            }

            ImGui::Separator();
            ImGui::Text("Outlines");
            ImGui::Checkbox("Outline", &cfg.outline);
            if (cfg.outline) 
            {
                ImGui::ColorEdit4("Outline Color", cfg.outlineColor, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_AlphaBar);
                ImGui::SliderFloat("Outline Thickness", &cfg.outlineThickness, 1.0f, 5.0f, "%.1f");
            }

            ImGui::EndTabItem();
        }
        //end main tab

        //config tab
        if (ImGui::BeginTabItem("config")) 
        {
            static char configNameBuffer[64] = "";
            static std::string selected_config = "";

            ImGui::InputText("##configname", configNameBuffer, IM_ARRAYSIZE(configNameBuffer));
            ImGui::SameLine();

            if (ImGui::Button("Save New")) 
            {
                std::string name(configNameBuffer);
                name.erase(std::remove_if(name.begin(), name.end(), [](char c) {
                    return strchr("\\/:*?\"<>|", c) != nullptr;
                    }), name.end());

                name.erase(0, name.find_first_not_of(" \t\n\r\f\v"));
                name.erase(name.find_last_not_of(" \t\n\r\f\v") + 1);

                if (!name.empty())
                {
                    if (config_system::Save(name)) 
                    {
                        configNameBuffer[0] = '\0';
                        selected_config = name;
                    }
                }
            }

            ImGui::Separator();
            ImGui::Text("Saved Configurations:");

            if (ImGui::ListBoxHeader("##configs_list", ImVec2(-FLT_MIN, 5 * ImGui::GetTextLineHeightWithSpacing()))) 
            {
                for (const auto& cfgName : config_system::GetAvailableConfigs()) 
                {
                    const bool is_selected = (selected_config == cfgName);

                    if (ImGui::Selectable(cfgName.c_str(), is_selected)) 
                    {
                        selected_config = cfgName;
                    }

                    if (is_selected) 
                    {
                        ImGui::SetItemDefaultFocus();
                    }
                }
                ImGui::ListBoxFooter();
            }

            ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), "Loaded: %s",
                config_system::GetCurrentConfigName().empty() ? "None" : config_system::GetCurrentConfigName().c_str());

            ImGui::Spacing();

            if (ImGui::Button("Load Selected", ImVec2(-FLT_MIN, 0))) 
            {
                if (!selected_config.empty()) {
                    config_system::Load(selected_config);
                }
            }

            if (ImGui::Button("Save Over Current", ImVec2(-FLT_MIN, 0))) 
            {
                if (!config_system::GetCurrentConfigName().empty()) {
                    config_system::Save(config_system::GetCurrentConfigName());
                }
            }

            if (ImGui::Button("Delete Selected", ImVec2(-FLT_MIN, 0))) 
            {
                if (!selected_config.empty()) {
                    config_system::Delete(selected_config);
                    selected_config = "";
                }
            }

            ImGui::EndTabItem();
        }
		//end config tab

        ImGui::EndTabBar();
    }

    ImGui::Separator();
    if (ImGui::Button("exit application", ImVec2(-1, 0))) 
    {
        cfg.is_running = false;
    }

    ImGui::Separator();
    ImGui::BeginChild("#Text", ImVec2(0, 20), false, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoMove);
    {
        ImGui::SetCursorPos(ImVec2{ 2, 2 });
        ImGui::Text("https://github.com/cacamelio/open-crosshair");
    }
    ImGui::EndChild();

    ImGui::End();
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) 
{

    if (!config_system::Initialize()) 
    {
        // well shit
    }

    if (!CreateOverlayWindow(hInstance, L"CrosshairOverlay")) return 1;
    if (!InitDirectX(g_hwnd)) { CleanupDeviceD3D(); return 1; }

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    io.IniFilename = nullptr;

    ImGui::StyleColorsDark();
    ImGui_ImplWin32_Init(g_hwnd);
    ImGui_ImplDX11_Init(g_pd3dDevice, g_pd3dDeviceContext);

    bool lastMenuState = true;
    ToggleClickThrough(!cfg.show_menu);

    MSG msg;
    ZeroMemory(&msg, sizeof(msg));
    while (cfg.is_running && msg.message != WM_QUIT) 
    {
        if (::PeekMessage(&msg, nullptr, 0U, 0U, PM_REMOVE)) 
        {
            ::TranslateMessage(&msg);
            ::DispatchMessage(&msg);
            continue;
        }

        if (GetAsyncKeyState(VK_INSERT) & 1) 
        {
            cfg.show_menu = !cfg.show_menu;
        }

        if (cfg.show_menu != lastMenuState) 
        {
            ToggleClickThrough(!cfg.show_menu);
            lastMenuState = cfg.show_menu;
        }

        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        RenderCrosshair();
        RenderMenu();

        ImGui::Render();

        const float clear_color_with_alpha[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
        g_pd3dDeviceContext->OMSetRenderTargets(1, &g_mainRenderTargetView, nullptr);
        g_pd3dDeviceContext->ClearRenderTargetView(g_mainRenderTargetView, clear_color_with_alpha);

        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

        g_pSwapChain->Present(1, 0);
    }

    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();

    CleanupDeviceD3D();
    ::DestroyWindow(g_hwnd);
    ::UnregisterClassW(L"CrosshairClass", GetModuleHandle(nullptr));

    return 0;
}
