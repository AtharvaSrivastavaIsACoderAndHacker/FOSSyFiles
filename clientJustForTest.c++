#include"oneInclude.h"
extern atomic<bool> stopFlag;

using namespace std;

bool appRunning = true;
bool exitApp = false;

int main(int argc, char const *argv[]){

    windowsWSAInitNClean(0); // init

    // userData UserData;
    // if(successCacheCreation) UserData = fetchUserData(&cacheDirJSON);

    // // Threads
    // std::ofstream multicastLog("./textFiles/multicastLogClient.txt", std::ios::app);
    // std::thread multicastReceiverThread([&]() {
    //     auto* oldBuf = std::cout.rdbuf(multicastLog.rdbuf());
    //     multicastReceiveDevicesDetailsInLAN();
    //     std::cout.rdbuf(oldBuf);
    // });

    // std::thread multicastBroadcasterThread([&]() {
    //     auto* oldBuf = std::cout.rdbuf(multicastLog.rdbuf());
    //     multicastTheIdentityInLAN(UserData.name, UserData.port);
    //     std::cout.rdbuf(oldBuf);
    // });
    
    // std::thread fileReceiver(receiveFileThread, peerWhoReceived.peerSocket,peerWhoReceived,12002, std::string("Received")+slash);
    
    
    

    
    // AppContext ctx = initSDL3();
    // initImGui(ctx);

    // // call gui
    // while (appRunning && !exitApp){
        


    // }
    




    
    // string server_ip;
    // cin>>server_ip;
    int port = 12000;
    
    connectTo("192.168.1.8", port, 12001, KEYS.publicKey, 12002, "CLIENT !");
    
    cout<<"Server Info --> "<<inet_ntoa(peerWhoReceived.peerAddr.sin_addr)<<":"<<ntohs(peerWhoReceived.peerAddr.sin_port)<<endl;
    keepAlive(peerWhoReceived);
    





    while(true){
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
    while(true){
        for (int i = 0; i < discoveredDevices.size(); i++){
                cout<<discoveredDevices[i].name<<endl;
            }
            cout<<discoveredDevices.size()<<endl;
    }

    // std::thread listener(listenFinal, KEYS.publicKey, 12005);

    // auto start = std::chrono::steady_clock::now();
    // bool success = defragmentDecryptAndReceiveAFile(peerWhoReceived.peerSocket,peerWhoReceived,12002, std::string("Received")+slash);
    // auto end = std::chrono::steady_clock::now();
    // auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    // if(success){
    //     std::ofstream out("textFiles/logs.txt", std::ios::app);
    //     std::string log = receivedFile.fileName+" "+std::to_string(receivedFile.fileSizeInBytes)+" "+std::to_string(receivedFile.chunkSizeInBytes)+" "+std::to_string(receivedFile.totalChunks)+" "+std::to_string(duration.count())+"  \n";
    //     out.write(log.data(), log.size());
    // }    
    // while (true) {
    //     std::this_thread::sleep_for(std::chrono::seconds(1));
    // }
        



    // stopAndCloseAll = true;
    // multicastReceiverThread.join();
    // multicastBroadcasterThread.join();
    // // listener.join();
    // fileReceiver.join();

    windowsWSAInitNClean(1); // clear
    std::cout<<"---------------------------------End Of Client thread Run ---- Log ends here at " + getCurrentTime()<<endl;
    
    return 0;
}


