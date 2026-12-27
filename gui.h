#define guiIncluded
#include "./libraries/imgui/imgui.h"
#include "./libraries/imgui/backends/imgui_impl_sdl3.h"
#include "./libraries/imgui/backends/imgui_impl_sdlgpu3.h"
#include <SDL3/SDL.h>
#include <string>
#include <vector>
#include <functional>
#include <cmath>
#include <algorithm>

#ifndef sharedStructsIncluded
#include "sharedStructs.h"
#endif

using namespace std;

struct ActionTile {
    std::string label;
    std::string subLabel;
    bool isToggle;
    bool isActive;
    ImU32 accentColor;
    std::function<void()> onClick;
};

struct AppContext {
    SDL_Window* window = nullptr;
    SDL_GPUDevice* gpu_device = nullptr;
    float main_scale = 1.0f; // Save this during SDL init so ImGui can use it
    ImGuiIO* io;
};

AppContext initImGui(AppContext& ctx) {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;
    ctx.io = &io;

    // Setup Dear ImGui style
    ImGuiStyle& style = ImGui::GetStyle();
    ImGui::StyleColorsDark();
    style.FrameRounding = 3.0f;
    style.GrabRounding = 3.0f;

    // Setup scaling using the value stored in ctx
    style.ScaleAllSizes(ctx.main_scale);
    style.FontScaleDpi = ctx.main_scale;

    if (!ImGui_ImplSDL3_InitForSDLGPU(ctx.window)) {
        printf("Error: ImGui_ImplSDL3_InitForSDLGPU() failed!\n");
    }
    ImGui_ImplSDLGPU3_InitInfo init_info = {};
    init_info.Device = ctx.gpu_device;
    init_info.ColorTargetFormat = SDL_GetGPUSwapchainTextureFormat(ctx.gpu_device, ctx.window);
    init_info.MSAASamples = SDL_GPU_SAMPLECOUNT_1;
    init_info.SwapchainComposition = SDL_GPU_SWAPCHAINCOMPOSITION_SDR;
    init_info.PresentMode = SDL_GPU_PRESENTMODE_VSYNC;
    ImGui_ImplSDLGPU3_Init(&init_info);

    return ctx;

}

AppContext initSDL3(){
    // Setup SDL
    // [If using SDL_MAIN_USE_CALLBACKS: all code below until the main loop starts would likely be your SDL_AppInit() function]
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD))
    {
        printf("Error: SDL_Init(): %s\n", SDL_GetError());
    }

    // Create SDL window graphics context
    float main_scale = SDL_GetDisplayContentScale(SDL_GetPrimaryDisplay());
    SDL_WindowFlags window_flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIDDEN | SDL_WINDOW_HIGH_PIXEL_DENSITY;
    SDL_Window* window = SDL_CreateWindow("Dear ImGui SDL3+SDL_GPU example", (int)(1280 * main_scale), (int)(800 * main_scale), window_flags);
    if (window == nullptr)
    {
        printf("Error: SDL_CreateWindow(): %s\n", SDL_GetError());
    }
    SDL_SetWindowPosition(window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
    SDL_ShowWindow(window);

    // Create GPU Device
    SDL_GPUDevice* gpu_device = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV | SDL_GPU_SHADERFORMAT_DXIL | SDL_GPU_SHADERFORMAT_MSL | SDL_GPU_SHADERFORMAT_METALLIB, true, nullptr);
    if (gpu_device == nullptr)
    {
        printf("Error: SDL_CreateGPUDevice(): %s\n", SDL_GetError());
    }

    // Claim window for GPU Device
    if (!SDL_ClaimWindowForGPUDevice(gpu_device, window))
    {
        printf("Error: SDL_ClaimWindowForGPUDevice(): %s\n", SDL_GetError());
    }
    SDL_SetGPUSwapchainParameters(gpu_device, window, SDL_GPU_SWAPCHAINCOMPOSITION_SDR, SDL_GPU_PRESENTMODE_VSYNC);
    AppContext app{window, gpu_device, main_scale, nullptr};
    return app;
}

InteractionReturn popup(std::string text, bool namePort = false){

    if(namePort){
        InteractionReturn result;
        ImGui::OpenPopup("FOSSyFiles : Dialog");
        ImGui::BeginPopupModal("FOSSyFiles : Dialog");
        ImGui::Text(text.c_str());

        static char name[128] = "";
        ImGui::InputText("Username", name, IM_ARRAYSIZE(name));
        static int port;
        ImGui::InputInt("Port", &port);

        if(name == "" || port == 0){
            ImGui::EndPopup();
            return result;
        }

        if (ImGui::Button("Submit")){
            result.str = std::string(name);
            result.value = port;
            result.decision = DialogResponse::Yes;
        }
        ImGui::EndPopup();
        return result;
    }

    InteractionReturn result;
    ImGui::BeginPopupModal("FOSSyFiles : Dialog");
    ImGui::Text(text.c_str());
    if (ImGui::Button("No"))
        result.decision = DialogResponse::No;
    ImGui::SameLine();
    if (ImGui::Button("Yes"))
        result.decision = DialogResponse::Yes;

    ImGui::EndPopup();
    return result;
}

void render(AppContext ctx, ImVec4 clear_color){
    // Rendering
    ImGui::Render();
    ImDrawData* draw_data = ImGui::GetDrawData();
    const bool is_minimized = (draw_data->DisplaySize.x <= 0.0f || draw_data->DisplaySize.y <= 0.0f);
    SDL_GPUCommandBuffer* command_buffer = SDL_AcquireGPUCommandBuffer(ctx.gpu_device);

    SDL_GPUTexture* swapchain_texture;
    SDL_WaitAndAcquireGPUSwapchainTexture(command_buffer, ctx.window, &swapchain_texture, nullptr, nullptr);

    if (swapchain_texture != nullptr && !is_minimized){
        ImGui_ImplSDLGPU3_PrepareDrawData(draw_data, command_buffer);

        SDL_GPUColorTargetInfo target_info = {};
        target_info.texture = swapchain_texture;
        target_info.clear_color = SDL_FColor { clear_color.x, clear_color.y, clear_color.z, clear_color.w };
        target_info.load_op = SDL_GPU_LOADOP_CLEAR;
        target_info.store_op = SDL_GPU_STOREOP_STORE;
        target_info.mip_level = 0;
        target_info.layer_or_depth_plane = 0;
        target_info.cycle = false;
        SDL_GPURenderPass* render_pass = SDL_BeginGPURenderPass(command_buffer, &target_info, 1, nullptr);

        ImGui_ImplSDLGPU3_RenderDrawData(draw_data, command_buffer, render_pass);

        SDL_EndGPURenderPass(render_pass);
    }
    SDL_SubmitGPUCommandBuffer(command_buffer);
}

void renderDeviceSidebar(const std::vector<DiscoveredDeviceInfo>& devices, int* selectedIdx, ConnectionFinal *CLIENTFULL) {

    ImGui::BeginChild("DeviceListSidebar", ImVec2(ImGui::GetWindowWidth()/6, 0.0f), true);

    ImGui::TextDisabled("Discovered Devices : (%zu)", devices.size());
    ImGui::Separator();

    if (devices.empty()) {
        ImGui::Spacing();
        ImGui::TextDisabled("Scanning for devices...");
    }

    const float rowHeight = 48.0f;
    const float iconSize = 36.0f;

    for (int i = 0; i < (int)devices.size(); ++i) {
        const DiscoveredDeviceInfo& device = devices[i];
        ImGui::PushID(i);

        ImVec2 rowStartPos = ImGui::GetCursorPos();
        bool isSelected = (*selectedIdx == i);

        if (ImGui::Selectable("##device_row", isSelected, ImGuiSelectableFlags_AllowOverlap, ImVec2(0.0f, rowHeight))) {
            *selectedIdx = i;
        }

        ImGui::SetCursorPos(ImVec2(rowStartPos.x + 6.0f, rowStartPos.y + (rowHeight - iconSize) * 0.5f));

        // Draw Device Icon (or fallback circle if no texture is provided)
        // if (device.iconTex) {
        //     ImGui::Image(device.iconTex, ImVec2(iconSize, iconSize));
        // } else {
        //     ImVec2 p = ImGui::GetCursorScreenPos();
        //     ImGui::GetWindowDrawList()->AddCircleFilled(
        //         ImVec2(p.x + iconSize * 0.5f, p.y + iconSize * 0.5f),
        //         iconSize * 0.5f,
        //         IM_COL32(75, 95, 120, 255)
        //     );
        //     ImGui::Dummy(ImVec2(iconSize, iconSize));
        // }

        // ImVec2 itemMax = ImGui::GetItemRectMax();
        // ImU32 dotColor = device.isOnline ? IM_COL32(60, 210, 100, 255) : IM_COL32(130, 130, 130, 255);
        // ImGui::GetWindowDrawList()->AddCircleFilled(ImVec2(itemMax.x - 4.0f, itemMax.y - 4.0f), 5.0f, dotColor);

        float textX = rowStartPos.x + iconSize + 16.0f;
        ImGui::SetCursorPos(ImVec2(textX, rowStartPos.y + 6.0f));
        ImGui::TextUnformatted(device.name.c_str());

        ImGui::SetCursorPos(ImVec2(textX, rowStartPos.y + 24.0f));
        // ImGui::PushStyleColor(ImGuiCol_Text, device.isOnline ? ImVec4(0.4f, 0.85f, 0.5f, 1.0f) : ImVec4(0.6f, 0.6f, 0.6f, 1.0f));
        ImGui::TextUnformatted(std::to_string(device.port).c_str());

        ImGui::SetCursorPos(ImVec2(rowStartPos.x, rowStartPos.y + rowHeight + ImGui::GetStyle().ItemSpacing.y));
        
        ImGui::PopID();
    }

    ImGui::SetCursorPos(ImVec2(ImGui::GetWindowWidth()*5/100, ImGui::GetWindowHeight()*90/100));
    if(CLIENTFULL->connected){
        ImGui::TextDisabled("Connected To: ");
        ImGui::TextDisabled(("    Name : " + std::string(CLIENTFULL->name)).c_str());
        ImGui::TextDisabled(("    Port : " + std::to_string(CLIENTFULL->filePort)).c_str());
        ImGui::TextDisabled(("    Latency : " + std::to_string(CLIENTFULL->latencyOfConnection)).c_str());
    }
    else{
        ImGui::TextDisabled("Not Connected !");
    }

    ImGui::EndChild();

}

// ai generated obviously
bool drawActionTile(const char* id, const ActionTile& tile, const ImVec2& size) {
    ImGui::PushID(id);
    ImVec2 pMin = ImGui::GetCursorScreenPos();
    ImVec2 pMax = ImVec2(pMin.x + size.x, pMin.y + size.y);

    bool clicked = ImGui::InvisibleButton("##tile_btn", size);
    bool hovered = ImGui::IsItemHovered();
    bool held = ImGui::IsItemActive();

    ImDrawList* drawList = ImGui::GetWindowDrawList();
    const float rounding = 12.0f;

    ImU32 bgCol = IM_COL32(34, 38, 46, 255);
    if (tile.isToggle && tile.isActive) {
        bgCol = IM_COL32(38, 52, 68, 255);
    }
    if (held) {
        bgCol = IM_COL32(28, 31, 38, 255);
    }
    drawList->AddRectFilled(pMin, pMax, bgCol, rounding);

    ImVec2 mousePos = ImGui::GetIO().MousePos;
    float distToCenter = std::hypot(
        mousePos.x - (pMin.x + size.x * 0.5f),
        mousePos.y - (pMin.y + size.y * 0.5f)
    );

    if (hovered || distToCenter < size.x * 1.15f) {
        drawList->PushClipRect(pMin, pMax, true);

        float radius = size.x * 0.85f;
        int steps = 14;
        int maxAlpha = hovered ? 42 : 16;

        for (int s = steps; s >= 1; --s) {
            float t = (float)s / (float)steps;
            float r = radius * t;
            int alpha = (int)(maxAlpha * (1.0f - t) * (1.0f - t));
            ImU32 glowCol = (tile.accentColor & 0x00FFFFFF) | (alpha << 24);
            drawList->AddCircleFilled(mousePos, r, glowCol, 32);
        }

        drawList->PopClipRect();
    }

    ImU32 borderCol = IM_COL32(62, 68, 82, 255);
    float borderThickness = 1.2f;

    if (tile.isToggle && tile.isActive) {
        borderCol = tile.accentColor;
        borderThickness = 2.0f;
    } else if (hovered) {
        borderCol = (tile.accentColor & 0x00FFFFFF) | (200 << 24);
        borderThickness = 1.8f;
    }
    drawList->AddRect(pMin, pMax, borderCol, rounding, 0, borderThickness);

    if (tile.isToggle) {
        ImVec2 badgePos(pMax.x - 16.0f, pMin.y + 16.0f);
        ImU32 dotCol = tile.isActive ? tile.accentColor : IM_COL32(95, 102, 115, 255);
        if (tile.isActive) {
            drawList->AddCircleFilled(badgePos, 8.0f, (tile.accentColor & 0x00FFFFFF) | (60 << 24));
        }
        drawList->AddCircleFilled(badgePos, 4.5f, dotCol);
    }

    ImVec2 labelSize = ImGui::CalcTextSize(tile.label.c_str());
    bool hasSub = !tile.subLabel.empty();
    float totalTextHeight = labelSize.y + (hasSub ? (ImGui::CalcTextSize(tile.subLabel.c_str()).y + 6.0f) : 0.0f);

    float startY = pMin.y + (size.y - totalTextHeight) * 0.5f;
    ImVec2 labelPos(pMin.x + (size.x - labelSize.x) * 0.5f, startY);

    ImU32 textCol = (hovered || (tile.isToggle && tile.isActive))
        ? IM_COL32(245, 248, 255, 255)
        : IM_COL32(205, 212, 224, 255);

    drawList->AddText(labelPos, textCol, tile.label.c_str());

    if (hasSub) {
        ImVec2 subSize = ImGui::CalcTextSize(tile.subLabel.c_str());
        ImVec2 subPos(pMin.x + (size.x - subSize.x) * 0.5f, startY + labelSize.y + 6.0f);
        ImU32 subCol = (tile.isToggle && tile.isActive)
            ? tile.accentColor
            : IM_COL32(130, 138, 155, 255);
        drawList->AddText(subPos, subCol, tile.subLabel.c_str());
    }

    ImGui::PopID();
    return clicked;
}

void renderActionGrid(ConnectionFinal* CLIENTFULL, bool* receiveEnabled, bool* exitListener, int* activeTab, bool* orderFromAfarToReset) {
    ImGui::BeginChild("ActionGridPanel", ImVec2(0.0f, 0.0f), true);

    ImGui::TextDisabled(CLIENTFULL->connected ? "Connected !" : "Hi there !");
    ImGui::Separator();
    ImGui::Spacing();

    std::vector<ActionTile> tiles;

    if (CLIENTFULL->connected) {
        tiles.push_back({
            "SEND",
            "Transfer Files",
            false,
            false,
            IM_COL32(75, 165, 255, 255),   // Cool Blue
            [&]() { *activeTab = 0; }
        });

        tiles.push_back({
            "RECEIVE",
            *receiveEnabled ? "ON" : "OFF",
            true,
            *receiveEnabled,
            IM_COL32(60, 215, 130, 255),   // Emerald Green
            [&]() { *receiveEnabled = !(*receiveEnabled); }
        });

        tiles.push_back({
            "CHAT",
            "Messaging",
            false,
            false,
            IM_COL32(175, 120, 255, 255),  // Soft Violet
            [&]() { *activeTab = 1; }
        });

        tiles.push_back({
            "SETTINGS",
            "",
            false,
            false,
            IM_COL32(180, 190, 210, 255),  // Silver Slate
            [&]() { *activeTab = 2; }
        });

        tiles.push_back({
            "DISCONNECT",
            "End Session",
            false,
            false,
            IM_COL32(245, 85, 95, 255),    // Coral Red
            [&]() { 
                *orderFromAfarToReset = true;
                CLIENTFULL->peerSocket = INVALID_SOCKET;}
        });
    } else {
        tiles.push_back({
            "REQUESTS",
            !*exitListener ? "ACCEPTING" : "PAUSED",
            true,
            *exitListener,
            IM_COL32(60, 215, 130, 255),   // Emerald Green
            [&]() { *exitListener = !(*exitListener);}
        });

        tiles.push_back({
            "SETTINGS",
            "",
            false,
            false,
            IM_COL32(180, 190, 210, 255),  // Silver Slate
            [&]() { *activeTab = 2; }
        });
    }

    const float spacing = 14.0f;
    const float availWidth = ImGui::GetContentRegionAvail().x;
    const float minSquareSize = 135.0f;
    const float maxSquareSize = 190.0f;

    int columns = (int)((availWidth + spacing) / (minSquareSize + spacing));
    if (columns < 1) columns = 1;
    if (columns > (int)tiles.size() && tiles.size() > 1) {
        columns = (int)tiles.size();
    }

    float squareSide = (availWidth - spacing * (columns - 1)) / (float)columns;
    squareSide = std::clamp(squareSide, minSquareSize, maxSquareSize);
    ImVec2 tileSize(squareSide, squareSide);

    float totalGridWidth = columns * squareSide + (columns - 1) * spacing;
    float startOffsetX = std::max(0.0f, (availWidth - totalGridWidth) * 0.5f);

    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(spacing, spacing));

    for (int i = 0; i < (int)tiles.size(); ++i) {
        if (i % columns == 0) {
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + startOffsetX);
        } else {
            ImGui::SameLine();
        }

        if (drawActionTile(tiles[i].label.c_str(), tiles[i], tileSize)) {
            if (tiles[i].onClick) {
                tiles[i].onClick();
            }
        }
    }

    ImGui::PopStyleVar();

    const float footerHeight = CLIENTFULL->connected ? 85.0f : 36.0f;
    if (ImGui::GetContentRegionAvail().y > footerHeight) {
        ImGui::SetCursorPosY(ImGui::GetWindowHeight() - footerHeight);
    } else {
        ImGui::Spacing();
    }

    ImGui::Separator();
    if (CLIENTFULL->connected) {
        ImGui::TextDisabled("Connected To: %s", CLIENTFULL->name);
        ImGui::TextDisabled("Port: %d  |  Latency: %d ms", CLIENTFULL->filePort, CLIENTFULL->latencyOfConnection);
    } else {
        ImGui::TextDisabled("Not Connected !");
    }

    ImGui::EndChild();
}
