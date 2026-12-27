// Shared Preprocessor Definitions / Macros --------------------------------------------------------------------------------------


#ifndef SHARED_TYPES_H
#define SHARED_TYPES_H

#include <cstdint>
#include "./libraries/json.hpp"
#include <filesystem>
#include <ctime>
#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <sstream>
#include <cstring>
#include <stdexcept>
#include <iomanip>
#include <memory>
#include <thread>
#include <atomic>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma once
#pragma comment(lib, "Ws2_32.lib")
#include <openssl/evp.h>
#include <openssl/rsa.h>
#include <openssl/err.h>
#include <stdexcept>


#define slash "\\"
#else
#include <sys/types.h>
#include <openssl/evp.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>


#define slash "/"
#endif


// Shared Inclusions ---------------------------------------------------------------------------------------------------------


#include"platformIndependent.h"
#define sharedStructsIncluded ;


// Shared Structures ---------------------------------------------------------------------------------------------------------


#pragma pack(push, 1)
struct KnockPacket {
    std::string selfName;
    char magic[128];
    uint16_t tcpReturn;
    char publicKey[256];
    uint32_t publicKeyLen;
    uint16_t filePort;
    int latencyOfConnection;
};
#pragma pack(pop)

struct Connection {
    std::string name;
    sockaddr_in peerAddr;
    int peerSocket;
    EVP_PKEY* publicKey;
    std::string sharedSecret;
};
struct ConnectionFinal {
    std::string name;
    EVP_PKEY* publicKey;
    std::string sharedSecret;
    std::string clientIPViaUdp;
    sockaddr_in peerAddr;
    int peerSocket;
    int filePort;
    int tcpReturn;
    int clientPortViaUdp;
    int latencyOfConnection;
    int connected = 0;
};

struct FileInfo {
    std::string fileName;
    std::string checksum;
    long fileSizeInBytes;
    int chunkSizeInBytes;
    long totalChunks;
};
struct DHKeyPair {
    EVP_PKEY* privateKey;
    EVP_PKEY* publicKey;
};
#endif


struct DiscoveredDeviceInfo {
    std::string ip;
    std::string name;
    uint16_t port;
};

enum class DialogResponse {
    Pending,
    Yes,
    No
};

struct InteractionReturn {
    std::string str;
    DialogResponse decision = DialogResponse::Pending;
    int value;
};

#pragma pack(push, 1)
struct MulticastedInfo {
    char name[64];
    char ip[46]; 
    uint16_t port;
    char magic[128];
};
#pragma pack(pop)
static_assert(sizeof(MulticastedInfo) == 46 + 128 + 2 + 64, "Struct size mismatch!");


struct userData {
    std::string name;
    uint16_t port;
};



// Shared Values/Constants ---------------------------------------------------------------------------------------------------


const std::string MULTICAST_IP = "239.255.0.1";
const int MULTICAST_PORT = 30001;


#ifdef _WIN32
// std::string standardCacheDir = "%LOCALAPPDATA%";
const char * standardCacheDir = std::getenv("LOCALAPPDATA");
#else
// std::string standardCacheDir = "$XDG_CACHE_HOME";
const char * standardCacheDir = std::getenv("XDG_CACHE_HOME");
#endif
namespace fs = std::filesystem;
fs::path cachePath = fs::path(standardCacheDir) / "FOSSyFiles";






// Shared Functions ---------------------------------------------------------------------------------------------------------


inline void windowsWSAInitNClean(int mode){
    if (mode == 0){
        #ifdef _WIN32
        // Windows needs WSAStartup/WSACleanup
        WSADATA wsaData;
        if (WSAStartup(MAKEWORD(2,2), &wsaData) != 0) {
            std::cerr << "WSAStartup failed\n";
        }
        #endif
        return;
    }
    else if(mode == 1){
        #ifdef _WIN32
        WSACleanup();
        #endif
        
    }
}

inline std::string getCurrentTime() {
    std::time_t now = std::time(nullptr);
    std::tm* localTime = std::localtime(&now);
    
    char buffer[80];
    // Format: 2026-11-24 08:24:00
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", localTime);
    
    return std::string(buffer);
}

inline fs::path initCacheFile(){
    int x = fs::create_directories(cachePath);
    if(x) {
        std::cout << "Cache Folder created : " << cachePath << std::endl;;
    }
    std::fstream file(fs::path(cachePath / "userData.json"), std::ios::in | std::ios::app);
    file.close();
    return fs::path(cachePath / "userData.json");
}


