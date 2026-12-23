#include "./libraries/json.hpp"

#ifndef sharedStructsIncluded
#include "sharedStructs.h"
#endif 

#ifndef guiIncluded
#include "gui.h"
#endif

inline int initUserDetailsIntoCacheIfCacheNotFoundOrCorrupted(fs::path* cacheDirJSON){
    // std::fstream file(*cacheDirJSON, std::ios::in | std::ios::out);
    // std::cout<<cacheDirJSON->string()<<std::endl;
    try{
            std::fstream file(*cacheDirJSON, std::ios::in | std::ios::out);
            nlohmann::json data = nlohmann::json::parse(file, nullptr, false);
            if (data.is_discarded()) {
                return 1;
            }   
            else{
                std::string name = data["name"];
                uint16_t port = data["port"];
                // std::cout<<name<<port<<std::endl;
            }
            file.close();
            return 0;
    }
    catch(const std::exception& fileIOError){
            std::cerr<<fileIOError.what()<<std::endl;
            return 1;
    }

}

inline int initUserDetails(fs::path* cacheDirJSON, std::string name, int port){
    std::fstream file(*cacheDirJSON, std::ios::in | std::ios::out);
    nlohmann::json data = nlohmann::json::parse(file, nullptr, false);
    if (data.is_discarded()){
        nlohmann::json data;
        data["name"] = name;
        data["port"] = port;
        file.clear();
        file.seekp(0);
        file << data.dump(4);
        return 1;
    }
    return 0;
}

userData fetchUserData(fs::path* cacheDirJSON){
    std::fstream file(*cacheDirJSON, std::ios::in | std::ios::out);
    nlohmann::json data = nlohmann::json::parse(file, nullptr, false);
    if (!data.is_discarded()){
        std::string name = data["name"];
        uint16_t port = data["port"];
        userData user = {name, port};
        return user;
    }   
    else{
        userData data;
        return data;
    }
}