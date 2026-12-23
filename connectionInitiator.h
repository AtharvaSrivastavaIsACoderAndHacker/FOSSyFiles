


#ifndef sharedStructsIncluded
#include "sharedStructs.h"
#endif

#ifndef ENDEincluded
#include "fragmentEncryptSend.h" // quick fix sry, ik this aint tech debt , maybe xd
#endif

#ifndef keyGenHeaderIncluded
#include "RSA_keygen.h"
#endif

using namespace std;

extern std::atomic<bool> connected;
ConnectionFinal peerWhoReceived;
extern atomic<bool> stopFlag;


#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #pragma comment(lib, "Ws2_32.lib")
#else
    #include <sys/types.h>
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <unistd.h>
#endif

extern DHKeyPair KEYS;



void udpKnocker(const string& server_ip, int udpPort, int tcpReturnPort, EVP_PKEY* publicKey, int filePort){
    socket_t udpSock = socket(AF_INET, SOCK_DGRAM, 0);
    if (udpSock == INVALID_SOCKET) {
        cerr << "UDP socket creation failed\n";
        return;
    }
    
    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    inet_pton(AF_INET, server_ip.c_str(), &serverAddr.sin_addr);
    serverAddr.sin_port = htons(udpPort);
    
    sockaddr_in selfAddr{};
    selfAddr.sin_family = AF_INET;
    selfAddr.sin_addr.s_addr = htonl(INADDR_ANY);
    selfAddr.sin_port = htons(tcpReturnPort);


    KnockPacket pkt{};
    memset(&pkt, 0, sizeof(pkt));
    strncpy(pkt.magic, "_____connectionRequestDatagram_____fossyfiles_____", sizeof(pkt.magic)-1);
    pkt.magic[sizeof(pkt.magic)-1] = '\0'; // ensure null termination
    pkt.tcpReturn = tcpReturnPort;
    pkt.filePort = filePort;
    std::string publicKeyTem = serializePublicKeyToString(publicKey);
    pkt.publicKeyLen = htonl(publicKeyTem.size());

    std::vector<char> packet(sizeof(KnockPacket) + publicKeyTem.size());
    memcpy(packet.data(), &pkt, sizeof(KnockPacket));
    memcpy(packet.data() + sizeof(KnockPacket),publicKeyTem.data(),publicKeyTem.size());
    
    int knocked = sendto(udpSock,packet.data(),packet.size(),0,(sockaddr*)&serverAddr,sizeof(serverAddr));
    cout<<"[connectionInitiator.h] Knocked : "<<knocked<<endl;
    closesocket(udpSock);

    peerWhoReceived.filePort = filePort;
}



void connectTo(const string& server_ip, int udpPort, int tcpReturnPort, EVP_PKEY* publicKey, int filePort){

    in_addr expectedIP{};
    inet_pton(AF_INET, server_ip.c_str(), &expectedIP);

    thread knockThread(udpKnocker, server_ip, udpPort, tcpReturnPort, publicKey, filePort);

    socket_t listenSock = socket(AF_INET, SOCK_STREAM, 0);
    if (listenSock == INVALID_SOCKET) {
        cerr << "[Initiator] -- TCP socket creation failed\n";
    }

    sockaddr_in listenAddr{};
    listenAddr.sin_family = AF_INET;
    listenAddr.sin_addr.s_addr = htonl(INADDR_ANY);
    listenAddr.sin_port = htons(tcpReturnPort);

    if (bind(listenSock, (sockaddr*)&listenAddr, sizeof(listenAddr)) == SOCKET_ERROR) {
        #ifdef _WIN32
        cerr << "[Initiator] -- Bind failed: " << WSAGetLastError() << "\n";
        #else
        perror("[Initiator] -- Bind failed -- linux ");
        #endif

    }

    if (listen(listenSock, 1) == SOCKET_ERROR) {
        #ifdef _WIN32
        cerr << "[Initiator] -- Listen failed: " << WSAGetLastError() << "\n";
        #else
        perror("[Initiator] -- Listen failed -- linux ");
        #endif
    }

    cout << "[ Initiator- connectTo() ] -- Waiting for TCP connection on port " << tcpReturnPort << "...\n";

    
    sockaddr_in serverAddr;
    socklen_t addrlen = sizeof(serverAddr);
    int tcpSock = accept(listenSock, (sockaddr*)&serverAddr, &addrlen);
    if (tcpSock == INVALID_SOCKET) {
        #ifdef _WIN32
        cerr << "[Initiator] -- Return Accept failed: " << WSAGetLastError() << "\n";
        #else
        perror("[Initiator] -- Return Accept failed -- linux ");
        #endif
    }
    if (serverAddr.sin_addr.s_addr != expectedIP.s_addr) {
        cout << "Unexpected peer IP!\n";
        closesocket(tcpSock);
        return;
    }


    


    //////// RECEIVE KEY
    KnockPacket pkt{};
    size_t totalReceived = 0;
    char *ptr = reinterpret_cast<char*>(&pkt);

    while (totalReceived < sizeof(KnockPacket)) {
        int n = recv(tcpSock, ptr + totalReceived, sizeof(KnockPacket) - totalReceived, 0);
        if (n <= 0) {
            #ifdef _WIN32
            std::cerr << "TCP recv failed: " << WSAGetLastError() << "\n";
            #else
            perror("TCP recv failed");
            #endif
        }
        totalReceived += n;
    }

    if (strncmp(pkt.magic, "_____connectionRequestDatagram_____fossyfiles_____", sizeof(pkt.magic)) != 0) {
        std::cerr << "[Initiator] Invalid knock packet received!\n";
    }

    

    uint32_t keyLen = ntohl(pkt.publicKeyLen);
    std::string key(keyLen, '\0');
    recvfrom(tcpSock, key.data(), keyLen, 0,(struct sockaddr*)&serverAddr, &addrlen);
    peerWhoReceived.publicKey = deserializePublicKeyFromString(key);
    std::string sharedSecret = deriveSharedSecret(KEYS.privateKey, peerWhoReceived.publicKey);
    std::string sharedSecretFinal = deriveAESKey256(sharedSecret);
    peerWhoReceived.sharedSecret = sharedSecretFinal;
    peerWhoReceived.latencyOfConnection = pkt.latencyOfConnection;

    /////////// done

    cout << inet_ntoa(serverAddr.sin_addr) << ": Has Agreed to Connect To You Via tcp on port : "
         << ntohs(serverAddr.sin_port) << "\n"
         << "Connected !" << "\n";


    
    
    peerWhoReceived.peerAddr = serverAddr;
    peerWhoReceived.peerSocket = tcpSock;
    peerWhoReceived.clientIPViaUdp = inet_ntoa(serverAddr.sin_addr);
    peerWhoReceived.clientPortViaUdp = ntohs(serverAddr.sin_port);

    stopFlag = true; // stop sending UDP knocks
    knockThread.join();

}

void keepAlive(ConnectionFinal peer){
    if (peer.connected){
            char heartBeatMessage[32] = "Hello Fron keepAlive() !";
            char receiveHeartBeat[32];
            int unaliveCounter = 0;
            while (true){
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
                int bytesSent = send(peer.peerSocket, heartBeatMessage,sizeof(heartBeatMessage),MSG_NOSIGNAL);

                recvfrom(peer.peerSocket, &receiveHeartBeat, sizeof(receiveHeartBeat),0, (struct sockaddr*)&peer.peerAddr, (socklen_t *)sizeof(peer.peerAddr));
                if(receiveHeartBeat[0] == '\0'){
                    unaliveCounter++;
                }
                strcpy(receiveHeartBeat, "");

                if(unaliveCounter > 10) {
                    connected = false;
                    {
                        peer.connected = false;
                        closesocket(peer.peerSocket);
                        break;
                    }
                }
                
            }
    }
}