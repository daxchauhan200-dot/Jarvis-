#ifndef GEMINI_CLIENT_HPP
#define GEMINI_CLIENT_HPP

#include <string>
#include "memory_manager.hpp"

class GeminiClient {
public:
    std::string sendMessage(const std::string& user_message,
                            MemoryManager& memory,
                            bool bt_connected);

private:
    std::string extractReplyText(const std::string& raw_json) const;
};

#endif
