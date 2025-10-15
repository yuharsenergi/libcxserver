#include <iostream>
#include <string>
#include <vector>
#include <thread>
#include <mutex>
#include <atomic>
#include <cstring>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sstream>
#include <map>
#include <stdexcept>
#include <algorithm>

#include "cxserver.hpp"

auto callback(const CXSspace::CXSRequest_t& request, CXSspace::CXSResponse_t& response)->void* {
    // std::cout << "[ <<< ][" << request.http.path << "] " << std::endl;

    // print all the header
    #if 0
    for (const auto& pair : request.headers) {
        std::cout << pair.first << ": " << pair.second << std::endl;
    }
    #endif
    // Set the response output
    response.payload = "<html><body><h2>OK!</h2></body></html>";
    // std::cout << "[ >>> ] " << response.payload << std::endl;
    
    return nullptr;
}

auto CXScreateErrorResponse(std::string_view _reqType, std::string_view _path)->std::string
{
    return "";
}

int main() {
    const int PORT = 8080;

    try {
        CXServer server(PORT);
        server.addPath("/", CXSspace::CXSRequestType_e::CXSTypeGet, callback);
        server.addPath("/", CXSspace::CXSRequestType_e::CXSTypePost, callback);
        
        server.addPath("/psl", CXSspace::CXSRequestType_e::CXSTypeGet, callback);
        server.addPath("/psl", CXSspace::CXSRequestType_e::CXSTypePost, callback);
        
        server.addPath("/psl_v2", CXSspace::CXSRequestType_e::CXSTypePost, callback);
        server.addPath("/psl_v2", CXSspace::CXSRequestType_e::CXSTypeGet, callback);

        server.start();

        std::cout << "Server is running. Press Enter to stop." << std::endl;
        std::cout << "You can connect using a web browser at http://0.0.0.0:" << PORT << " or with 'curl 0.0.0.0:" << PORT << "'" << std::endl;
        
        // Wait for user input to stop the server
        std::cin.get();

        std::cout << "Stopping server..." << std::endl;
        server.stop();

    } catch (const std::exception& e) {
        std::cerr << "Caught exception in main: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}