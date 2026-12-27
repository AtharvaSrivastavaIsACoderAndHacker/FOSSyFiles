#include<iostream>
#include "listenForConnections.h"
#include <thread>
#include <string>
#ifdef _WIN32
  #include <conio.h>
#else
  #include <termios.h>
  #include <unistd.h>
#endif

#ifndef sharedStructsIncluded
#include "sharedStructs.h"
#endif

#ifndef guiIncluded
#include "gui.h"
#endif



atomic<bool> stopListening(false);
mutex mtx;
condition_variable cv;
bool newRequest = false;
bool acceptConnection = false;
bool decisionReady = false;
ConnectionRequest pendingRequest;
ServerInfo server{};
std::atomic<bool> connected(false);
std::atomic<bool> disconnected(true);
bool connectionInitialsDone = false;
bool exitNow = false;
bool asking = false;
bool stopTHIS = false;
string clientIPViaUdp;
int clientPortViaUdp;
atomic<bool> stopFlag(false);

mutex mtxForGUIPopup;
condition_variable cvForGUIPopup;
bool popupAskingForConnection = false;
bool popupAnswered = false;
bool Connect = false;
bool orderFromAfarToReset = false;

extern DHKeyPair KEYS;

// #pragma once
bool listenerStarted = false;


using namespace std;


void listenFinal(EVP_PKEY* publicKey, uint16_t port, std::string name){

    // RESET
    startOflistenFinal:
    stopListening = false;
    newRequest = false;
    acceptConnection = false;
    decisionReady = false;
    pendingRequest = {};
    server = {};
    connected = false;
    disconnected = true;
    connectionInitialsDone = false;
    exitNow = false;
    asking = false;
    stopTHIS = false;
    stopFlag = false;
    popupAskingForConnection = false;
    popupAnswered = false;
    Connect = false;
    orderFromAfarToReset = false;
    CLIENTFULL = {};
    CLIENT = {};


    std::thread listenerThread(listenAndAccept, port);
    int unaliveCounter = 0;

    while (!exitNow){

        ConnectionRequest requestCopy;
        
        
        if (newRequest) {
            requestCopy = pendingRequest;
        }
        

        if(asking && newRequest && !exitNow){
            cout<<asking<<"[listen.h] New connection request from : "<<CLIENT.name<<" ("<<clientIPViaUdp<<") "<<endl;
            cout.flush();
            {   
                {   
                    unique_lock<mutex> lock(mtxForGUIPopup);
                    popupAskingForConnection = true;
                }
                cvForGUIPopup.notify_one(); // notify main thread   

                if(exitNow) break;
                unique_lock<mutex> lock(mtxForGUIPopup);
                cvForGUIPopup.wait(lock, [](){ return popupAnswered; });
                {   

                    lock_guard<mutex> lock(mtx);
                    acceptConnection = Connect;
                    decisionReady = true;
                    newRequest = false;
                    asking = false;
                }

            }
            cv.notify_one();
            cout<<"[listen.h] Asked whether to connect with : "<<CLIENT.name<<" ("<<inet_ntoa(pendingRequest.clientAddr.sin_addr)<<") "<<endl;
            Connect = false;
            popupAnswered = false;
            popupAskingForConnection = false;
        }



        if(connected && !connectionInitialsDone && !exitNow){
            disconnected = false;
            cout<<"[listen.h] Connected to : "<<CLIENT.name<<" ("<<inet_ntoa(CLIENTFULL.peerAddr.sin_addr)<<") "<<endl;

            // SEND KEY
            KnockPacket keypayload{};
            memset(&keypayload, 0, sizeof(keypayload));
            strncpy(keypayload.magic, "_____connectionRequestDatagram_____fossyfiles_____", sizeof(keypayload.magic)-1);
            keypayload.magic[sizeof(keypayload.magic)-1] = '\0';
            std::string serialized = serializePublicKeyToString(publicKey);
            keypayload.publicKeyLen = htonl(serialized.size());
            keypayload.latencyOfConnection = CLIENTFULL.latencyOfConnection;
            name = name.substr(0, 64);
            strncpy(keypayload.selfName, name.c_str(), sizeof(name.c_str()));

            sockaddr_in clientAddrForKeyShare{};
            clientAddrForKeyShare.sin_family = AF_INET;
            inet_pton(AF_INET, clientIPViaUdp.c_str(), &clientAddrForKeyShare.sin_addr);
            clientAddrForKeyShare.sin_port = htons(CLIENTFULL.peerAddr.sin_port);

            bool headerSent = sendAll( CLIENTFULL.peerSocket , &keypayload, sizeof(keypayload));
            bool keySent = headerSent && sendAll( CLIENTFULL.peerSocket , serialized.data(), serialized.size());
            // int bytesSent = send(CLIENT.clientSocket, reinterpret_cast<char*>(&keypayload), sizeof(keypayload), 0);
            // int bytesKeySent = sendto(CLIENT.clientSocket, serialized.data(), serialized.size(), 0,(sockaddr*)&CLIENT.clientAddr, sizeof(CLIENT.clientAddr));
            if (!headerSent) {
                cout<<"[listen.h] Key info not sent!"<<endl;
            }

            if (!keySent) {
                cout<<"[listen.h] Key not sent!"<<endl;
            }

            std::string sharedSecret = deriveSharedSecret(KEYS.privateKey, CLIENTFULL.publicKey);
            std::string sharedSecretFinal = deriveAESKey256(sharedSecret);
            CLIENTFULL.sharedSecret = sharedSecretFinal;
            CLIENTFULL.connected = 1;

            connectionInitialsDone = true;            
            {
                lock_guard<mutex> lock(mtx);
                stopListening = true;
                decisionReady = true;  // sote hue kumbakaran ki 4th generation ko jagane ke liye
            }
            stopListening = true;
            cv.notify_all();
            listenerThread.join();
        }

        if(connected && connectionInitialsDone && !exitNow){
            timeval timeout{};
            timeout.tv_sec = 0;
            timeout.tv_usec = 250000;
    
            setsockopt(
                CLIENTFULL.peerSocket,
                SOL_SOCKET,
                SO_RCVTIMEO,
                &timeout,
                sizeof(timeout)
            );
            // detect disconnection --> if disconnection -- connected and connectionInitialsDone = false
            std::this_thread::sleep_for(std::chrono::milliseconds(250));

            char receiveHeartBeat[32];
            char heartBeatMessage[32] = "Hello";
            send(CLIENTFULL.peerSocket, heartBeatMessage,sizeof(heartBeatMessage),MSG_NOSIGNAL);

            if(exitNow) goto end;
            
            int bytesReceived = recv(CLIENTFULL.peerSocket, &receiveHeartBeat, sizeof(receiveHeartBeat),0);

            // cout<<"unaliveCounter : "<<unaliveCounter<<endl;
            // cout<<"connected : "<<connected<<endl;
            // cout<<"heartbeat : "<<receiveHeartBeat<<endl;
            cout.flush();

            if(bytesReceived == 0 || bytesReceived < 0){
                disconnected = true;
            }
            if(receiveHeartBeat[0] == '\0'){
                unaliveCounter++;
            }
            strcpy(receiveHeartBeat, "");
            if(unaliveCounter > 8) {
                disconnected = true;
            }

            if(disconnected){ // ie : disconnected after a successful connection & listening is stopped
                connected = false;
                connectionInitialsDone = false;
                {
                    lock_guard<mutex> lock(mtx);
                    stopListening = false;
                    CLIENTFULL.connected = false;
                    closesocket(CLIENTFULL.peerSocket);
                    unaliveCounter = 0;
                    cout<<"[listen.h] Disconnected from : "<<CLIENTFULL.name<<" ("<<clientIPViaUdp<<") "<<endl;
                    CLIENTFULL = {};
                    goto startOflistenFinal;
                }
            }
        }   
        if(orderFromAfarToReset && !exitNow){ // ie : soneone else ordered to disconnect
                connected = false;
                connectionInitialsDone = false;
                orderFromAfarToReset = false;
                {
                    lock_guard<mutex> lock(mtx);
                    stopListening = false;
                    CLIENTFULL.connected = false;
                    closesocket(CLIENTFULL.peerSocket);
                    unaliveCounter = 0;
                    cout<<"[listen.h] Disconnected from upon external orders : "<<CLIENTFULL.name<<" ("<<clientIPViaUdp<<") "<<endl;
                    CLIENTFULL = {};
                    goto startOflistenFinal;
                }
            }  
    }

    end:
    stopListening = true;
    cv.notify_all();
    listenerThread.join();
}