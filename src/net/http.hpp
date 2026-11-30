#pragma once

#include <string>
#include <map>
#include <optional>


struct HttpResponse {
    std::string body = "";
    std::string content_type = "text/html; charset=utf-8";

    std::string status = "404 Not Found";
    std::map<std::string, std::string> additional_headers = {{"Connection", "close"}};
};

std::optional<std::string> map_get(
    const std::map<std::string, std::string>& map,
    const std::string& key
);

bool isGETConnectionUpgrade(const std::map<std::string, std::string>& headers);

HttpResponse handleGet(std::string path_str);

// TODO: add sendAll() for handling larger files that'll get segmented on the way
int send_response(int socket, const HttpResponse& response);
