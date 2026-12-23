#define guiIncluded
#include "./libraries/imgui/imgui.h"
#include "./libraries/imgui/backends/imgui_impl_sdl3.h"
#include "./libraries/imgui/backends/imgui_impl_sdlgpu3.h"
#include <SDL3/SDL.h>

#ifndef sharedStructsIncluded
#include "sharedStructs.h"
#endif

using namespace std;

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