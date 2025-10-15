/*******************************************************************************
 * @file libcxserver.cpp
 * @author Ergi (yuharsenergi@gmail.com)
 * @brief 
 * @version 1.0.0
 * @date 2025-10-14
 * 
 * @copyright MIT License
 * Copyright (c) 2025 ergi
 * 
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
 ********************************************************************************/
#include <algorithm>
#include <arpa/inet.h>
#include <atomic>
#include <cstring>
#include <iomanip>
#include <fstream>
#include <iostream>
#include <map>
#include <mutex>
#include <netinet/in.h>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <sstream>
#include <thread>
#include <unistd.h>
#include <vector>

#include "cxserver.hpp"


/*******************************************************************************************************************
*  .d8888b. 88888888888     d8888 88888888888 8888888 .d8888b.       8888888888 888     888 888b    888  .d8888b.  *
* d88P  Y88b    888        d88888     888       888  d88P  Y88b      888        888     888 8888b   888 d88P  Y88b *
* Y88b.         888       d88P888     888       888  888    888      888        888     888 88888b  888 888    888 *
*  "Y888b.      888      d88P 888     888       888  888             8888888    888     888 888Y88b 888 888        *
*     "Y88b.    888     d88P  888     888       888  888             888        888     888 888 Y88b888 888        *
*       "888    888    d88P   888     888       888  888    888      888        888     888 888  Y88888 888    888 *
* Y88b  d88P    888   d8888888888     888       888  Y88b  d88P      888        Y88b. .d88P 888   Y8888 Y88b  d88P *
*  "Y8888P"     888  d88P     888     888     8888888 "Y8888P"       888         "Y88888P"  888    Y888  "Y8888P"  *
********************************************************************************************************************/

namespace {
    // Logger method to accept formatted log messages
    template<typename... Args>
    void CXSlogger(Args... args) {
        std::ostringstream oss;
        (oss << ... << args); // Fold expression (C++17 and later)
        const std::string logMessage = oss.str();
        std::cout << logMessage << "\n"; // Log to console (or file)
    }

    /**
     * @brief Parses HTTP-style headers from raw request data.
     * @param payload The string containing the raw HTTP request.
     * @return A map of header keys to header values.
     */
    void CXSparseHeaders(const std::string& payload, CXSspace::CXSHeader& headers) {
        std::istringstream request_stream(payload);
        std::string line;

        // The first line is the request line (e.g., GET / HTTP/1.1), we can skip it for header parsing.
        std::getline(request_stream, line);

        // Parse header lines
        while (std::getline(request_stream, line) && !line.empty() && line != "\r") {
            size_t colon_pos = line.find(':');
            if (colon_pos != std::string::npos) {
                std::string key = line.substr(0, colon_pos);
                // Skip the space after the colon
                std::string value = line.substr(colon_pos + 2);
                // Remove trailing carriage return if present
                if (!value.empty() && value.back() == '\r') {
                    value.pop_back();
                }
                headers[key] = value;
            }
        }
    }

    // Function to parse the first line of an HTTP request from a string buffer
    void CXSparseRequestLine(const std::string& payload, CXSspace::CXSRequestLine_t& parsed) {
        // Find the position of the first occurrence of "\r\n"
        size_t pos = payload.find("\r\n");
        std::string firstLine;

        // Check if the delimiter was found
        if (pos != std::string::npos) {
            // Extract the substring up to the delimiter
            firstLine = payload.substr(0, pos);
        } else {
            // If no delimiter, assume the whole payload is the request line
            firstLine = payload;
        }

        // CXSspace::CXSRequestLine_t parsed;
        std::stringstream ss(firstLine);

        // Extract the three space-separated components
        ss >> parsed.method >> parsed.path >> parsed.HTMLversion;

        return;
    }

    /**
     * @brief Function to set formatted time for HTTP response header
     * 
     * @return
     */
    void CXSgetDatetime(std::string& output) {
        std::time_t now = std::time(nullptr); // Get the current time
        std::tm tm; // Create a tm object to hold the time
        gmtime_r(&now, &tm); // Thread-safe version of gmtime

        // Use std::ostringstream to construct the datetime string
        std::ostringstream oss;
        oss << std::put_time(&tm, "%a, %d %b %Y %H:%M:%S GMT");

        output = oss.str(); // Assign the formatted string to the output reference
    }

    // Function to create default error response
    auto CXScreateErrorResponse(std::string_view _reqType, std::string_view _path)->std::string {
        // Construct the payload directly
        std::string _payload = "<!DOCTYPE html>\n"
                            "\t<html lang=\"en\">\n"
                            "\t<head>\n"
                            "\t\t<meta charset=\"utf-8\">\n"
                            "\t\t<title>Error</title>\n"
                            "\t</head>\n"
                            "\t<body>\n"
                            "\t\t<pre>Cannot " + std::string(_reqType) + std::string(_path) + "</pre>\n"
                            "\t</body>\n"
                            "</html>\n";

        std::string current_date;
        CXSgetDatetime(current_date);
        // Using std::string::reserve to minimize reallocations for the response
        std::string rsp;
        rsp.reserve(100 + current_date.length() + _payload.length()); // Reserve an estimated size

        rsp.append("HTTP/1.1 200 OK\r\n")
        .append("Date: ").append(current_date).append("\r\n")
        .append("Content-Type: text/html; charset=utf-8\r\n")
        .append("Content-Length: ").append(std::to_string(_payload.length())).append("\r\n\r\n")
        .append(_payload);

        return rsp; // Returning a std::string directly
    }

    void CXSdefaultNotFoundHTML(std::string& rsp) {
        rsp = "<div id=\"main\"> <div class=\"fof\"> <h1>Ups! Your page not found.</h1> <h3><a href=\"/\">Click here to go back home</a></h3> </div> </div> <style> *{ transition: all 0.6s; } html { height: 100%; } body{ font-family: 'Lato', sans-serif; color: #888; margin: 0; } #main{ display: table; width: 100%; height: 100vh; text-align: center; } .fof{ display: table-cell; vertical-align: middle; } .fof h1{ font-size: 50px; display: inline-block; padding-right: 12px; animation: type .5s alternate infinite; } @keyframes type{ from{box-shadow: inset -3px 0px 0px #888;} to{box-shadow: inset -3px 0px 0px transparent;} } h3 { margin: 0; } a { display: inline-block; padding: 12px 24px; background-color: #888; color: white; text-decoration: none; border-radius: 5px; box-shadow: 0 4px 8px rgba(0, 123, 255, 0.3); transition: background-color 0.3s, transform 0.3s; } a:hover { background-color: #0056b3; transform: translateY(-2px); } a:active { transform: translateY(0); } </style>";
    }

    // Function to read the icon file
    auto readFile(const std::string& filePath)->std::string {
        std::ifstream ifs(filePath, std::ios::binary);
        if (!ifs) {
            return "";  // Return empty string if the file cannot be opened
        }
        return std::string((std::istreambuf_iterator<char>(ifs)),
                            (std::istreambuf_iterator<char>()));
    }

    auto CXShandleFavicon()->std::string {
        std::string current_date;
        CXSgetDatetime(current_date);

        // Load and serve the favicon
        std::string iconData = readFile("static/favicon.ico");
        if (iconData.empty()) {
            std::string rsp = "Favicon not found.";
            // Handle the case when the icon is not found
            return "HTTP/1.1 404 Not Found\r\n"
                "Server: CXServer\r\n"
                "Date : " + current_date + "\r\n" +
                "Content-Length: "+ std::to_string(rsp.length()) + "\r\n"
                "Content-Type: text/plain\r\n\r\n" + rsp;
        }
        return "HTTP/1.1 200 OK\r\n"
                "Server: CXServer\r\n"
                "Date : " + current_date + "\r\n" +
                "Content-Type: image/x-icon\r\n"
                "Content-Length: " + std::to_string(iconData.size()) + "\r\n\r\n" +
                iconData;  // Append the binary icon data
    }

    auto CXShandle404NotFoundURL()->std::string {
        std::string current_date;
        CXSgetDatetime(current_date);

        // Load and serve the default 404.html
        std::string payload = readFile("static/404.html");
        if (payload.empty()) {
            std::string rsp;
            CXSdefaultNotFoundHTML(rsp);
            // Handle the case when the icon is not found
            return "HTTP/1.1 404 Not Found\r\n"
                "Server: CXServer\r\n"
                "Date : " + current_date + "\r\n" +
                "Content-Type: text/html; charset=utf-8\r\n"
                "Content-Length: " + std::to_string(rsp.size()) + "\r\n\r\n" +
                    rsp;
        }
        return "HTTP/1.1 404 Not Found\r\n"
                    "Content-Type: text/html; charset=utf-8\r\n"
                    "Server: CXServer\r\n"
                    "Date : " + current_date + "\r\n" +
                    "Connection: closed\r\n"
                    "Content-Length: " + std::to_string(payload.size()) + "\r\n\r\n" +
                    payload;  // Append the binary icon data
    }

    /**
     * @brief Function helper to convert request type class enum to string
     * 
     * @param type 
     * @return std::string 
     */
    auto CXShtmlTypeToString(CXSspace::CXSRequestType_e type)->std::string {
        switch (type)
        {
            case CXSspace::CXSRequestType_e::CXSTypeGet: return "GET";
            case CXSspace::CXSRequestType_e::CXSTypePut: return "PUT";
            case CXSspace::CXSRequestType_e::CXSTypePost: return "POST";
            case CXSspace::CXSRequestType_e::CXSTypeHead: return "HEAD";
            case CXSspace::CXSRequestType_e::CXSTypeDelete: return "DELETE";
            case CXSspace::CXSRequestType_e::CXSTypeUnknown:
            default: break;
        }
        return "Unknown";
    }

    auto CXScreateResponseBadRequest()->std::string {
        std::string response;
        std::string current_date;
        CXSgetDatetime(current_date);

        std::string payload = "Bad Request!";
        response = "HTTP/1.1 400 Bad Request\r\n"
                    "Server: CXServer\r\n"
                    "Connection: closed\r\n"
                    "Date : " + current_date + "\r\n" +
                    "Content-Type: text/html; charset=utf-8\r\n"
                    "Content-Length: " + std::to_string(payload.length()) + "\r\n\r\n" +
                    payload;
        return response;
    }
}

/*************************************************************************************************
888b     d888        d8888 8888888 888b    888      8888888888 888     888 888b    888  .d8888b.  
8888b   d8888       d88888   888   8888b   888      888        888     888 8888b   888 d88P  Y88b 
88888b.d88888      d88P888   888   88888b  888      888        888     888 88888b  888 888    888 
888Y88888P888     d88P 888   888   888Y88b 888      8888888    888     888 888Y88b 888 888        
888 Y888P 888    d88P  888   888   888 Y88b888      888        888     888 888 Y88b888 888        
888  Y8P  888   d88P   888   888   888  Y88888      888        888     888 888  Y88888 888    888 
888   "   888  d8888888888   888   888   Y8888      888        Y88b. .d88P 888   Y8888 Y88b  d88P 
888       888 d88P     888 8888888 888    Y888      888         "Y88888P"  888    Y888  "Y8888P"  
**************************************************************************************************/

// --- Implementation of CXServer Class ---

CXServer::CXServer(int port)
    : port_(port), server_socket_fd_(-1), is_running_(false) {}

CXServer::~CXServer() {
    if (is_running_) {
        stop();
    }
}

void CXServer::start() {
    // 1. Create a socket
    server_socket_fd_ = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket_fd_ == -1) {
        throw std::runtime_error("Failed to create socket: " + std::string(strerror(errno)));
    }

    // 2. Set socket options to allow address reuse
    int opt = 1;
    if (setsockopt(server_socket_fd_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        close(server_socket_fd_);
        throw std::runtime_error("Failed to set socket options: " + std::string(strerror(errno)));
    }

    // 3. Bind the socket to an IP and port
    sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(port_);

    if (bind(server_socket_fd_, reinterpret_cast<struct sockaddr*>(&server_addr), sizeof(server_addr)) < 0) {
        close(server_socket_fd_);
        throw std::runtime_error("Failed to bind socket: " + std::string(strerror(errno)));
    }

    // 4. Listen for connections
    if (listen(server_socket_fd_, SOMAXCONN) < 0) {
        close(server_socket_fd_);
        throw std::runtime_error("Failed to listen on socket: " + std::string(strerror(errno)));
    }

    // 5. Start the accepting loop in a separate thread
    is_running_ = true;
    server_thread_ = std::thread(&CXServer::CXSacceptLoop, this);

    CXSlogger("Server started on port ", port_, ". Listening for connections...");
}

void CXServer::stop() {
    is_running_ = false;

    // Shutdown the socket to unblock the accept() call in the server thread
    if (server_socket_fd_ != -1) {
        shutdown(server_socket_fd_, SHUT_RDWR);
        close(server_socket_fd_);
        server_socket_fd_ = -1;
    }
    
    // Wait for the main server thread to finish
    if (server_thread_.joinable()) {
        server_thread_.join();
    }

    CXSlogger("Server shutting down. Waiting for client threads to finish...");

    // Wait for all client threads to finish
    // A lock is needed as client threads might be finishing and trying to remove themselves
    std::lock_guard<std::mutex> lock(clients_mutex_);
    for (auto& t : client_threads_) {
        if (t.joinable()) {
            t.join();
        }
    }
    client_threads_.clear();

    CXSlogger("Server stopped completely.");
}

void CXServer::CXSacceptLoop() {
    while (is_running_) {
        sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);

        int client_socket = accept(server_socket_fd_, reinterpret_cast<struct sockaddr*>(&client_addr), &client_len);

        if (client_socket < 0) {
            // This can happen when we shut down the server socket.
            // If the server is no longer running, we can just exit the loop.
            if (!is_running_) {
                break;
            }
            std::cerr << "Error accepting connection: " << strerror(errno) << std::endl;
            continue;
        }

        // Get client IP address for logging
        char client_ip[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &client_addr.sin_addr, client_ip, INET_ADDRSTRLEN);
        // CXSlogger("Accepted connection[" + std::to_string(client_socket) +"] from ", client_ip, ":", ntohs(client_addr.sin_port));

        // Create a new thread to handle the client
        std::lock_guard<std::mutex> lock(clients_mutex_);
        client_threads_.emplace_back(&CXServer::CXShandleClient, this, client_socket);
    }
    CXSlogger("Accept loop finished.");
}

void CXServer::CXShandleClient(int client_socket) {
    std::string request_data; /* All the payload including the header and body (if any)*/
    std::string body_data;
    std::string response;
    std::string contentLengthstr;

    char buffer[10000] = {0};
    CXSspace::CXSHeader headers;
    CXSspace::CXSRequestLine_t requestLine;
    size_t headerEnd;

    // Setup for select
    fd_set read_fds;
    struct timeval timeout;
    int activity;
    size_t contentLength;
    ssize_t bytes_received;

    while (true) {
        // Set the timeout for 5 seconds
        timeout.tv_sec = 2;  // Seconds
        timeout.tv_usec = 0; // Microseconds

        // Clear the set
        FD_ZERO(&read_fds);
        FD_SET(client_socket, &read_fds);

        // Wait for data to be available on the socket or timeout
        activity = select(client_socket + 1, &read_fds, nullptr, nullptr, &timeout);
        
        if (activity < 0) {
            std::cerr << "Error in select: " << strerror(errno) << std::endl;
            close(client_socket);
            return; // Exit on error
        } else if (activity == 0) {
            std::cout << "No data received in 5 seconds, closing connection." << std::endl;
            close(client_socket);
            return; // Timeout occurred, close the socket
        }
        
        memset(buffer, 0, sizeof(buffer));
        bytes_received = recv(client_socket, buffer, sizeof(buffer) - 1, 0);
        if (bytes_received == 0) {
            CXSlogger("Client ", client_socket, " disconnected gracefully.");
            close(client_socket);
            return;  // Exit the function early if the client disconnected
        } else if (bytes_received < 0){
            std::cerr << "Error receiving data: " << strerror(errno) << std::endl;
            close(client_socket);
            return;  // Exit on error
        }

        // Append received data to request_data
        request_data.append(buffer, bytes_received);

        // Check if we've received the full headers
        headerEnd = request_data.find("\r\n\r\n");
        if (headerEnd == std::string::npos) {
            continue;
        }

        /* Get The HTML Path and method */
        CXSparseRequestLine(request_data, requestLine);

        /* Parse the request header */
        CXSparseHeaders(request_data, headers);
        getHeader(headers, "Content-Length", contentLengthstr);

        /* if content length found */
        if (!contentLengthstr.empty()) {
            contentLength = std::stoi(contentLengthstr);
            // Check Content-Length to see if we have the full body
            size_t bodyStart = headerEnd + 4;
            if (request_data.length() - bodyStart >= contentLength) {
                body_data = request_data.substr(bodyStart);
            } else {
                continue;
            }
        }

        // Parse the HTML/HTTP headers from the request
        if (headers.empty()) {
            CXSlogger("No headers found or request format not recognized.");
            response = CXScreateResponseBadRequest();
        } else {
            response = CXScreateResponse(requestLine, headers, request_data, body_data);
        }

        ssize_t bytes_sent = send(client_socket, response.c_str(), response.length(), 0);
        if (bytes_sent < 0) {
            std::cerr << "Error sending data: " << strerror(errno) << std::endl;
        }

        /* Reset all after used. */
        headers.clear();
        request_data.clear();
        body_data.clear();

        requestLine.HTMLversion.clear();
        requestLine.path.clear();
        requestLine.method.clear();
        response.clear();

        // TODO Add keep alive here after send response
        // break; // We have the complete request
    }

    // Clean up: close the socket
    close(client_socket);
}

void CXServer::addPath(const std::string& path,
             CXSspace::CXSRequestType_e method, 
             auto (*callbackFunction)(const CXSspace::CXSRequest_t&, CXSspace::CXSResponse_t&) -> void*) {

    if (path.empty()) {
        return;
    }

    // Check for duplicates using std::find_if
    auto it = std::find_if(paths.begin(), paths.end(), [&](const CXSspace::CXSpath_t& entry) {
        return entry.path == path && entry.method == method; 
    });

    if (it != paths.end()) {
        CXSlogger("Path already registered: ", CXShtmlTypeToString(method), " ", path);
        return; // Exit if we find a duplicate
    }

    CXSlogger("Path successfully registered: ", CXShtmlTypeToString(method), " ", path);
    paths.push_back({path, method, callbackFunction});
}

// Method to get the registered path and returned the struct
CXSspace::CXSpath_t* CXServer::CXSgetPath(const std::string& search_path) {
    if (search_path.empty()) {
        return nullptr;
    }

    // Check for duplicates using std::find_if
    auto it = std::find_if(paths.begin(), paths.end(), [&](const CXSspace::CXSpath_t& entry) {
        return entry.path == search_path; 
    });

    /* if path found, return the path */
    if (it != paths.end()) {
        return &(*it); // Correct way to get a pointer to the found element
    }

    return nullptr;
}

// Method to get header key and value
void CXServer::getHeader(const CXSspace::CXSHeader& headers, const std::string& key, std::string& output) {
    if (key.empty()) {
        return;
    }

    auto it = headers.find(key);
    if (it != headers.end()) {
        output = it->second;  // Return the value associated with Content-Length
    } else {
        output = "";  // Return an empty string if Content-Length is not found
    }
}

// Example function to create a response
auto CXServer::CXScreateResponse(const CXSspace::CXSRequestLine_t& requestLine,
                                     const CXSspace::CXSHeader& header,
                                     const std::string& payload,
                                     const std::string& body)->std::string {
    std::string response;
    std::string current_date;
    CXSgetDatetime(current_date);

    if (requestLine.path == "/favicon.ico") {
        return CXShandleFavicon();
    }

    CXSspace::CXSpath_t* found_path = CXSgetPath(requestLine.path);
    if (found_path == nullptr) {
        if (requestLine.path != "/") {
            /* Handle if path not found and not the default "/" */
            return CXShandle404NotFoundURL();
        } else {
            response = "HTTP/1.1 200 OK\r\n"
                       "Server: CXServer\r\n"
                       "Connection: closed\r\n"
                       "Date : " + current_date + "\r\n" +
                       "Content-Type: text/html; charset=utf-8\r\n\r\n"
                       "<html><body><h2>Hello! You are ready to connect!</h2></body></html>";
        }
    } else {
        CXSspace::CXSResponse_t _response;

        CXSspace::CXSRequest_t _request;
        _request.body = body;
        _request.http = requestLine;
        _request.headers = header;
        _request.payload = payload;

        (*found_path->callbackFunction)(_request, _response);
        response = "HTTP/1.1 200 OK\r\n"
                    "Server: CXServer\r\n"
                    "Connection: closed\r\n"
                    "Connection: keep-alive\r\n"
                    "Keep-Alive: timeout=5, max=10\r\n"
                    "Date : " + current_date + "\r\n" +
                    "Content-Type: text/html; charset=utf-8\r\n"
                    "Content-Length: " + std::to_string(_response.payload.length()) + "\r\n\r\n" +
                    _response.payload;  // Append the binary icon data
    }

    return response;
}