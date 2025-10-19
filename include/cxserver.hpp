/********************************************************************************
 * @file cxserver.hpp
 * @author Ergi (yuharsenergi@gmail.com)
 * @brief Collection functions of all the csvr main runtime functions
 * @version 1.0.0
 * @date 2025-10-14
 * 
 * @copyright Copyright (c) 2023 Yuharsen Ergi
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 * 
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 * 
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 * 
********************************************************************************/
#ifndef LIBCXSERVER_HPP
#define LIBCXSERVER_HPP

#include <string>
#include <sstream>
#include <string_view>
#include <unordered_map>


namespace CXSspace {
    enum class CXSContentType_e {
        CXSNoContentType = 0,           /**< If no content-type key not found in the incoming header request payload. Usually it comes from a not POST request. */
        CXSApplication_Json,            /**< If the content-type of the incoming body request payload is "application/json". Usually it comes from a POST request, or to set application/json content-type in the response payload. */
        CXSApplication_Js,              /**< If the content-type of the incoming body request payload is "application/javascript". Usually it comes from a POST request, or to set application/javascript content-type in the response payload. */
        CXSText_Js,                     /**< If the content-type of the incoming body request payload is "text/javascript". Usually it comes from a POST request, or to set text/javascript content-type in the response payload. */
        CXSText_Css,                    /**< If the content-type of the incoming body request payload is "text/css". Usually it comes from a POST request, or to set text/css content-type in the response payload. */
        CXSText_Html,                   /**< If the content-type of the incoming body request payload is "text/html". Usually it comes from a POST request, or to set text/html content-type in the response payload */
        CXSText_Plain,                  /**< If the content-type of the incoming body request payload is "text/plain". Usually it comes from a POST request, or to set text/plain content-type in the response payload */
        CXSImage_XIcon,                 /**< If the content-type of the incoming body request payload is "image/x-icon". Usually it comes from a POST request, or to set image/x-icon content-type in the response payload */
    };
    
    enum class CXSRequestType_e {
        CXSTypeUnknown = 0,       /**< If the CXSRequestType_e variable is not set or the payload is not in HTTP Format / malformed. */
        CXSTypeGet,               /**< If incoming request type is GET */
        CXSTypePut,               /**< If incoming request type is PUT */
        CXSTypePost,              /**< If incoming request type is POST */
        CXSTypeHead,              /**< If incoming request type is HEAD */
        CXSTypeDelete,            /**< If incoming request type is DELETE */
    };

    /* Type handling for header map<key, value> */
    using CXSHeader = std::unordered_map<std::string, std::string>; // Assuming CXSHeader is defined this way

    struct CXSRequestLine_t {
        std::string method;
        std::string path;
        std::string HTMLversion;
    };

    typedef struct {
        CXSHeader headers;
        std::string payload;
    }CXSResponse_t;

    typedef struct {
        struct CXSRequestLine_t http;
        CXSspace::CXSHeader headers;
        std::string payload;
        std::string body;
    }CXSRequest_t;

    typedef struct{
        std::string path;
        CXSRequestType_e method;
        void *(*callbackFunction) (const CXSRequest_t&, CXSResponse_t&);
    } CXSpath_t;
}


/**
 * @class CXServer
 * @brief A C++ class for an asynchronous multi-threaded TCP server.
 *
 * This class encapsulates the logic for creating a TCP server that listens on a
 * specified port. It handles each incoming client connection in a separate thread,
 * allowing for asynchronous processing of multiple clients concurrently.
 */
class CXServer {
public:

    /**
     * @brief Constructs a CXServer object.
     * @param port The port number on which the server will listen.
     */
    explicit CXServer(int port);

    /**
     * @brief Destructor. Stops the server and cleans up resources.
     */
    ~CXServer();

    // Delete copy constructor and assignment operator
    CXServer(const CXServer&) = delete;
    CXServer& operator=(const CXServer&) = delete;

    /**
     * @brief Starts the server.
     *
     * Initializes the server socket and starts a dedicated thread to accept
     * incoming client connections.
     * @throw std::runtime_error on failure to initialize.
     */
    void start();

    /**
     * @brief Stops the server.
     *
     * Shuts down the server gracefully, closing all connections and joining
     * all running threads.
     */
    void stop();

    /**
     * @brief Add URL Path
     * 
     * @param path 
     */
    void addPath(const std::string& path,
                 CXSspace::CXSRequestType_e method, 
                 auto (*callbackFunction)(const CXSspace::CXSRequest_t&, CXSspace::CXSResponse_t&) -> void*);

#if 0
    /**
     * @brief Get all registered path
     * 
     * @return 
     */
    const std::vector<CXSspace::CXSpath_t>& getPaths() const;
#endif
    /**
     * @brief Get the header key, and return the value
     * 
     * @param[in] headers 
     * @param[in] key 
     * @return std::string The returned value of the header
     */
    void getHeader(const CXSspace::CXSHeader& headers, const std::string& key, std::string& output);
    
    /**
     * @brief 
     * 
     */
    void wait();


private:
    /**
     * @brief Get the HTML Path
     * 
     * @param search_path 
     * @return CXSspace::CXSpath_t* 
     */
    CXSspace::CXSpath_t* CXSgetPath(const std::string& search_path);

    /**
     * @brief The main server loop for accepting new connections.
     *
     * This function runs in a separate thread and continuously listens for
     * new clients. When a client connects, it spawns a new thread to handle it.
     */
    void CXSacceptLoop();

    /**
     * @brief Handles communication with a single client.
     *
     * This function runs in its own thread for each client. It reads data
     * from the client, echoes it back, and handles disconnection.
     * @param client_socket The file descriptor for the client's socket.
     */
    void CXShandleClient(int client_socket);

    auto CXScreateResponse(const CXSspace::CXSRequestLine_t& requestLine, 
                        const CXSspace::CXSHeader& header,
                        const std::string& payload,
                        const std::string& body)->std::string;

    /* Variables listed below */
    int port_;
    int MAX_WORKER;
    std::atomic<int> server_socket_fd_;
    std::atomic<bool> is_running_;
    std::thread server_thread_[4];
    std::mutex clients_mutex_;
    std::vector<std::thread> client_threads_;
    std::vector<CXSspace::CXSpath_t> paths;  // Vector to hold registered paths
    std::vector<pid_t> worker_pids;
};

#endif