#include "oneInclude.h"

using namespace std;

bool appRunning = true;
bool exitApp = false;
 
int main(int argc, char const *argv[]){

    windowsWSAInitNClean(0); // init
    
    userData UserData;
    if(successCacheCreation) UserData = fetchUserData(&cacheDirJSON);

    // Threads
    std::ofstream multicastLog("./textFiles/multicastLogMain.txt", std::ios::app);
    std::thread multicastReceiverThread([&]() {
        auto* oldBuf = std::cout.rdbuf(multicastLog.rdbuf());
        multicastReceiveDevicesDetailsInLAN();
        std::cout.rdbuf(oldBuf);
    });

    std::thread multicastBroadcasterThread([&]() {
        auto* oldBuf = std::cout.rdbuf(multicastLog.rdbuf());
        multicastTheIdentityInLAN(UserData.name, UserData.port);
        std::cout.rdbuf(oldBuf);
    });
    // std::thread listener(listenFinal, KEYS.publicKey, 12000); listener.join();
    // std::thread fileReceiver(receiveFileThread, CLIENTFULL.peerSocket, CLIENTFULL, CLIENTFULL.filePort, std::string("Received")+slash);
    


    AppContext ctx = initSDL3();
    initImGui(ctx);
    ImVec4 clear_color = ImVec4(0.45f, 0.55f, 0.60f, 1.00f);


    // call gui
    bool show_another_window = false;
    while (appRunning && !exitApp){
        SDL_Event event;
        while (SDL_PollEvent(&event))
        {
            ImGui_ImplSDL3_ProcessEvent(&event);
            if (event.type == SDL_EVENT_QUIT)
                exitApp = true;
            if (event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED && event.window.windowID == SDL_GetWindowID(ctx.window))
                exitApp = true;
        }

        // [If using SDL_MAIN_USE_CALLBACKS: all code below would likely be your SDL_AppIterate() function]
        if (SDL_GetWindowFlags(ctx.window) & SDL_WINDOW_MINIMIZED)
        {
            SDL_Delay(10);
            continue;
        }

        // Start the Dear ImGui frame
        ImGui_ImplSDLGPU3_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        ImGui::NewFrame();

        

        // 2. Show a simple window that we create ourselves. We use a Begin/End pair to create a named window.
        {
            static float f = 0.0f;
            static int counter = 0;

            ImGui::Begin("Hello, world!");                          // Create a window called "Hello, world!" and append into it.

            ImGui::Text("This is some useful text.");               // Display some text (you can use format strings too)
            ImGui::Checkbox("Demo Window", &show_another_window);      // Edit bools storing our window open/close state
            ImGui::Checkbox("Another Window", &show_another_window);

            ImGui::SliderFloat("float", &f, 0.0f, 1.0f);            // Edit 1 float using a slider from 0.0f to 1.0f
            ImGui::ColorEdit3("clear color", (float*)&clear_color); // Edit 3 floats representing a color

            if (ImGui::Button("Button"))                            // Buttons return true when clicked (most widgets return true when edited/activated)
                counter++;
            ImGui::SameLine();
            ImGui::Text("counter = %d", counter);

            ImGui::Text("Application average %.3f ms/frame (%.1f FPS)", 1000.0f / ctx.io->Framerate, ctx.io->Framerate);
            ImGui::End();
        }

        // 3. Show another simple window.
        if (show_another_window)
        {
            ImGui::Begin("Another Window", &show_another_window);   // Pass a pointer to our bool variable (the window will have a closing button that will clear the bool when clicked)
            ImGui::Text("Hello from another window!");
            if (ImGui::Button("Close Me"))
                show_another_window = false;
            ImGui::End();
        }

        // Rendering
        ImGui::Render();
        ImDrawData* draw_data = ImGui::GetDrawData();
        const bool is_minimized = (draw_data->DisplaySize.x <= 0.0f || draw_data->DisplaySize.y <= 0.0f);

        SDL_GPUCommandBuffer* command_buffer = SDL_AcquireGPUCommandBuffer(ctx.gpu_device); // Acquire a GPU command buffer

        SDL_GPUTexture* swapchain_texture;
        SDL_WaitAndAcquireGPUSwapchainTexture(command_buffer, ctx.window, &swapchain_texture, nullptr, nullptr); // Acquire a swapchain texture

        if (swapchain_texture != nullptr && !is_minimized)
        {
            // This is mandatory: call ImGui_ImplSDLGPU3_PrepareDrawData() to upload the vertex/index buffer!
            ImGui_ImplSDLGPU3_PrepareDrawData(draw_data, command_buffer);

            // Setup and start a render pass
            SDL_GPUColorTargetInfo target_info = {};
            target_info.texture = swapchain_texture;
            target_info.clear_color = SDL_FColor { clear_color.x, clear_color.y, clear_color.z, clear_color.w };
            target_info.load_op = SDL_GPU_LOADOP_CLEAR;
            target_info.store_op = SDL_GPU_STOREOP_STORE;
            target_info.mip_level = 0;
            target_info.layer_or_depth_plane = 0;
            target_info.cycle = false;
            SDL_GPURenderPass* render_pass = SDL_BeginGPURenderPass(command_buffer, &target_info, 1, nullptr);

            // Render ImGui
            ImGui_ImplSDLGPU3_RenderDrawData(draw_data, command_buffer, render_pass);

            SDL_EndGPURenderPass(render_pass);
        }

        // Submit the command buffer
        SDL_SubmitGPUCommandBuffer(command_buffer);
        
        
    }
    
    


    // if (CLIENTFULL.connected){
        // while(true){
        //     int x; cin>>x; if(x!=69) continue;
        //     std::string path = "./sample/minecraft.png";
        //     fragmentEncryptAndSendAFile(path, CLIENT.clientSocket, CLIENTFULL, calculate_file_sha256(path));    
        // }
    // }
    // while (true) {
    //     std::this_thread::sleep_for(std::chrono::seconds(1));
    // }

    
    
    
    stopAndCloseAll = true;
    multicastReceiverThread.join();
    multicastBroadcasterThread.join();
    // listener.join();
    // fileReceiver.join();

    windowsWSAInitNClean(0); // clear
    std::cout<<"---------------------------------End Of Main thread Run ---- Log ends here at " + getCurrentTime()<<endl;

    return 0;
}