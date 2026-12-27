    #include "oneInclude.h"

    using namespace std;
    
    int main(int argc, char const *argv[]){
        
        windowsWSAInitNClean(0); // init

        int successCacheCreation = initUserDetailsIntoCacheIfCacheNotFoundOrCorrupted(&cacheDirJSON);
        userData UserData;
        UserData = fetchUserData(&cacheDirJSON);
        InteractionReturn result;


        AppContext ctx = initSDL3();
        ctx = initImGui(ctx);
        ImVec4 clear_color = ImVec4(0.45f, 0.55f, 0.60f, 1.00f);
        bool appRunning = true;
        bool exitApp = false;

        std::thread multicastReceiverThread;
        std::thread multicastBroadcasterThread;
        std::thread listener;
        std::thread fileReceiver;
        bool multicastThreadsStarted = false;
        bool listenerStarted = false;
        InteractionReturn popupAnswer;
        std::ofstream multicastLog("./textFiles/multicastLogMain.txt", std::ios::app);
        int selectedDeviceInList = 0;


        // Main Loop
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

            if (SDL_GetWindowFlags(ctx.window) & SDL_WINDOW_MINIMIZED){
                SDL_Delay(10);
                continue;
            }

            ImGui_ImplSDLGPU3_NewFrame();
            ImGui_ImplSDL3_NewFrame();
            ImGui::NewFrame();

            const ImGuiViewport* viewport = ImGui::GetMainViewport();
            ImGui::SetNextWindowPos(viewport->WorkPos);
            ImGui::SetNextWindowSize(viewport->WorkSize);

            ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoTitleBar
                                        | ImGuiWindowFlags_NoCollapse
                                        | ImGuiWindowFlags_NoResize
                                        | ImGuiWindowFlags_NoMove
                                        | ImGuiWindowFlags_NoBringToFrontOnFocus
                                        | ImGuiWindowFlags_NoNavFocus;

            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));

            ImGui::Begin("FOSSy Files", nullptr, windowFlags);
            ImGui::PopStyleVar();

            // Fetching details is cache is lost !
            if(successCacheCreation){
                result = popup("Enter your Username and Port for Network Discovery and Communication (Note: File Transfer Port is different !)", true);
                if (result.decision != DialogResponse::Pending){
                        initUserDetails(&cacheDirJSON, result.str, result.value);
                        successCacheCreation = 0;
                        UserData = fetchUserData(&cacheDirJSON);
                }
            }


            // Threads
            if(!successCacheCreation && !multicastThreadsStarted){
                multicastReceiverThread = std::thread([&]() {
                    auto* oldBuf = std::cout.rdbuf(multicastLog.rdbuf());
                    multicastReceiveDevicesDetailsInLAN();
                    std::cout.rdbuf(oldBuf);
                });

                multicastBroadcasterThread = std::thread([&]() {
                    auto* oldBuf = std::cout.rdbuf(multicastLog.rdbuf());
                    multicastTheIdentityInLAN(UserData.name, UserData.port);
                    std::cout.rdbuf(oldBuf);
                });
                multicastThreadsStarted = true;
            }
            // Listener
            if(!exitNow && !listenerStarted && !connected){
                listener = std::thread(listenFinal, KEYS.publicKey, UserData.port, UserData.name);
                listenerStarted = true;
                cout<<"[main] Started Listener/Responder/KeySendernReceiver/ConnectionManager Thread !"<<endl;
            }

            // Handle Dialogs for Incoming Connections
            if(popupAskingForConnection){ 
                ImGui::OpenPopup("FOSSyFiles : Dialog");
                popupAnswer = popup("New connection request from : " + clientIPViaUdp);
                if (popupAnswer.decision != DialogResponse::Pending){
                    lock_guard<mutex> lock(mtxForGUIPopup);
                    Connect = (popupAnswer.decision == DialogResponse::Yes)?(true):(false);
                    popupAnswered = true;
                    cvForGUIPopup.notify_one();
                }  
            }
            
            // Load DiscoveredDevices Sidebar
            renderDeviceSidebar(discoveredDevices, &selectedDeviceInList, &CLIENTFULL);

            // fileReceiver = std::thread(receiveFileThread, CLIENTFULL.peerSocket, CLIENTFULL, CLIENTFULL.filePort, std::string("Received")+slash);






            // Breathing Room



        
            
            ImGui::End();
            render(ctx, clear_color);
        }
        
        


        // if (CLIENTFULL.connected){
            // while(true){
            //     int x; cin>>x; if(x!=69) continue;
            //     std::string path = "./sample/minecraft.png";
            //     fragmentEncryptAndSendAFile(path, CLIENT.clientSocket, CLIENTFULL, calculate_file_sha256(path));    
            // }
        // }cout<<UserData.name<<UserData.port<<endl;
        // while (true) {
        //     std::this_thread::sleep_for(std::chrono::seconds(1));
        // }

        



        
        if (listener.joinable())
        listener.join();
        
        if (fileReceiver.joinable())
        fileReceiver.join();
        
        if (multicastReceiverThread.joinable())
        multicastReceiverThread.join();
        
        if (multicastBroadcasterThread.joinable())
        multicastBroadcasterThread.join();

        stopAndCloseAll = true;

        windowsWSAInitNClean(0); // clear
        std::cout<<"---------------------------------End Of Main thread Run ---- Log ends here at " + getCurrentTime()<<endl;

        return 0;
    }