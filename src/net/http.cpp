#include "http.hpp"

#include <algorithm> // any_of(), find()
#include <filesystem> // paths logic
#include <format>   // format()
#include <sstream>  // loading files as strings
#include <fstream>  // loading files as strings
#include <system_error>
#include <strings.h> // strcasecmp()
#include <sys/socket.h>


namespace fs = std::filesystem;

namespace {
    const fs::path ROOT_DIR = fs::canonical("public");

    const std::map<std::string, std::string> MIME_TYPES{
        {".html", "text/html; charset=utf-8"},
        {".css", "text/css"},
        {".js", "text/javascript"},
        {".json", "application/json"},
        {".gif", "image/gif"},
        {".png", "image/png"},
        {".jpg", "image/jpeg"},
        {".jpeg", "image/jpeg"}
    };


    // bool isExtensionLegal(std::string ext) {
    //     const auto it = MIME_TYPES.find(ext);
    //     return (it != MIME_TYPES.end());
    // }
    std::optional<std::string> getExtensionMIMEType(std::string ext) {
        const auto it = MIME_TYPES.find(ext);
        if (it == MIME_TYPES.end()) {
            return std::nullopt;
        }
        return it->second;
    }

    std::optional<std::string> getFileContents(fs::path path) {
        std::ifstream t(path.string());
        if (!t) return std::nullopt;

        std::stringstream buffer;
        buffer << t.rdbuf();
        return buffer.str();
    }
}


std::optional<std::string> map_get(
    const std::map<std::string, std::string>& map, 
    const std::string& key) {
    
    const auto it = map.find(key);
    if (it == map.end()) {
        return std::nullopt;
    }
    return it->second;
}

// NOTE: This entire function was written by ChatGPT and NOT reviewed
bool isGETConnectionUpgrade(const std::map<std::string, std::string>& headers) {
    std::istringstream connection(map_get(headers, "Connection").value_or(""));

    for (std::string token; std::getline(connection, token, ','); ) {
        const auto first = token.find_first_not_of(" \t");
        if (first == std::string::npos) continue;

        const auto last = token.find_last_not_of(" \t");
        token = token.substr(first, last - first + 1);

        if (token.size() == 7 && strcasecmp(token.c_str(), "Upgrade") == 0) {
            return true;
        }
    }

    return false;
}

HttpResponse handleGet(std::string path_str) {
    const bool has_bad_byte = std::any_of(
        path_str.begin(), path_str.end(),
        [](unsigned char c) { return c <= 0x20 || c == 0x7F; }
    );
    if (
        !path_str.starts_with("/") || 
        path_str.starts_with("//") || 
        path_str.find("\\") != std::string::npos || 
        has_bad_byte
    ) {
        return HttpResponse{
            .status = "400 Bad Request"
        };
    }

    fs::path relpath = ROOT_DIR / fs::path(path_str).relative_path();

    // make sure the path does not escape ROOT_DIR
    std::error_code ec;
    const fs::path resolved = fs::canonical(relpath, ec);
    if (ec) return {};
    const auto relative = resolved.lexically_relative(ROOT_DIR);
    if (relative.empty() || *relative.begin() == "..") {
        return {};
    }

    if (fs::is_regular_file(resolved)) { // handle file fetch
        if (auto content_type = getExtensionMIMEType(resolved.extension().string())) {
            if (auto body = getFileContents(resolved)) {
                return HttpResponse{
                    .body = *body,
                    .content_type = *content_type,
                    .status = "200 OK"
                };
            }
            // couldn't open file stream -> nullopt
        }
        return {};
    }

    else if (fs::is_directory(resolved)) { // handle directory fetch
        if (!path_str.ends_with("/")) {
            return HttpResponse{
                .body = "",
                .status = "302 Found",
                .additional_headers = {{"Location", path_str + "/"}, {"Connection", "close"}}
            };
        }
        // see if there's an index.html
        fs::path index_path = resolved / fs::path("index.html");
        if (fs::is_regular_file(index_path)) {
            auto content_type = getExtensionMIMEType(index_path.extension().string());
            if (auto body = getFileContents(index_path); body && content_type) {
                return HttpResponse{
                    .body = *body,
                    .content_type = *content_type,
                    .status = "200 OK"
                };
            }
            // couldn't open file stream or file not in legal MIME types -> nullopt
        }
        // if no index.html in that directory -> fetch nothing
        return {};
    }

    else { // handle nothing to serve
        return {};
    }
}


int send_response(
    int socket,
    const HttpResponse& response
) {
    std::string additional_headers = "";
    for (auto header : response.additional_headers) {
        additional_headers += std::format("{}: {}\r\n", header.first, header.second);
    }

    if (response.status == "101 Switching Protocols") {
        const auto packet = std::format(
            "HTTP/1.1 {}\r\n{}\r\n", response.status, additional_headers
        );
        return send(socket, packet.data(), packet.size(), 0);
    }

    std::string outgoing_packet = std::format(
        "HTTP/1.1 {}\r\n"
        "{}"
        "Content-Type: {}\r\n"
        "Content-Length: {}\r\n"
        "\r\n"
        "{}",

        response.status,
        additional_headers,
        response.content_type,
        response.body.size(), 
        response.body
    );
    return send(socket, outgoing_packet.c_str(), outgoing_packet.size(), 0);
}
