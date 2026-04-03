#include "LobsterParser.h"
#include <fstream>
#include <sstream>
#include <iostream>

namespace client {

LobsterParser::LobsterParser(const std::string& filepath) : filepath_(filepath) {}

std::vector<LobsterMessage> LobsterParser::parse() {
    std::vector<LobsterMessage> messages;
    std::ifstream file(filepath_);
    
    if (!file.is_open()) {
        std::cerr << "Failed to open lobster file: " << filepath_ << "\n";
        return messages;
    }

    std::string line;
    while (std::getline(file, line)) {
        std::stringstream ss(line);
        std::string token;
        LobsterMessage msg;

        try {
            // Time
            if (!std::getline(ss, token, ',')) continue;
            msg.time = std::stod(token);

            // Event Type
            if (!std::getline(ss, token, ',')) continue;
            msg.event_type = std::stoi(token);

            // Order ID
            if (!std::getline(ss, token, ',')) continue;
            msg.order_id = std::stoull(token);

            // Size — parse signed first: stoull("-1") silently wraps to ULLONG_MAX
            if (!std::getline(ss, token, ',')) continue;
            long long size = std::stoll(token);
            if (size <= 0) continue;
            msg.size = static_cast<uint64_t>(size);

            // Price — LOBSTER uses negative/sentinel prices on some records; skip them
            if (!std::getline(ss, token, ',')) continue;
            long long price = std::stoll(token);
            if (price <= 0) continue;
            msg.price = static_cast<uint64_t>(price);

            // Direction
            if (!std::getline(ss, token, ',')) continue;
            msg.direction = std::stoi(token);
        } catch (const std::exception&) {
            // Skip malformed lines instead of crashing the replay
            continue;
        }

        messages.push_back(msg);
    }
    
    return messages;
}

} // namespace client
