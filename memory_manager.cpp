#include "memory_manager.hpp"
#include <fstream>
#include <sstream>
#include <cstdlib>
#include <algorithm>

MemoryManager::MemoryManager(const std::string& config_path, const std::string& memory_path)
    : config_path_(config_path), memory_path_(memory_path) {
    loadConfig();
    loadHabits();
}

std::string MemoryManager::escapeJson(const std::string& input) {
    std::string out;
    out.reserve(input.size() + 16);
    for (unsigned char c : input) {
        switch (c) {
            case '\"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b"; break;
            case '\f': out += "\\f"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (c < 0x20) {
                    char buf[8];
                    snprintf(buf, sizeof(buf), "\\u%04x", c);
                    out += buf;
                } else {
                    out += static_cast<char>(c);
                }
        }
    }
    return out;
}

std::string MemoryManager::extractJsonString(const std::string& json, const std::string& key) {
    std::string pattern = "\"" + key + "\"";
    size_t pos = json.find(pattern);
    if (pos == std::string::npos) return "";

    pos = json.find(':', pos + pattern.size());
    if (pos == std::string::npos) return "";

    pos = json.find('"', pos + 1);
    if (pos == std::string::npos) return "";

    std::string result;
    for (size_t i = pos + 1; i < json.size(); ++i) {
        char c = json[i];
        if (c == '\\' && i + 1 < json.size()) {
            char next = json[++i];
            switch (next) {
                case '"':  result += '"'; break;
                case '\\': result += '\\'; break;
                case 'n':  result += '\n'; break;
                case 'r':  result += '\r'; break;
                case 't':  result += '\t'; break;
                case '/':  result += '/'; break;
                default:   result += next; break;
            }
        } else if (c == '"') {
            break;
        } else {
            result += c;
        }
    }
    return result;
}

bool MemoryManager::loadConfig() {
    std::lock_guard<std::mutex> lock(mutex_);
    std::ifstream in(config_path_);
    if (!in.is_open()) {
        const char* env_key = std::getenv("GEMINI_API_KEY");
        if (env_key) config_.gemini_api_key = env_key;
        return false;
    }

    std::stringstream ss;
    ss << in.rdbuf();
    std::string content = ss.str();

    std::string val;
    val = extractJsonString(content, "gemini_api_key");
    if (!val.empty()) config_.gemini_api_key = val;

    // Allow environment variable to override placeholder key
    const char* env_key = std::getenv("GEMINI_API_KEY");
    if (env_key && (config_.gemini_api_key.empty() || config_.gemini_api_key == "YOUR_GEMINI_API_KEY_HERE")) {
        config_.gemini_api_key = env_key;
    }

    val = extractJsonString(content, "gemini_model");
    if (!val.empty()) config_.gemini_model = val;

    val = extractJsonString(content, "phone_name");
    if (!val.empty()) config_.phone_name = val;

    val = extractJsonString(content, "phone_mac_address");
    if (!val.empty()) config_.phone_mac_address = val;

    val = extractJsonString(content, "windows_com_port");
    if (!val.empty()) config_.windows_com_port = val;

    val = extractJsonString(content, "linux_rfcomm_device");
    if (!val.empty()) config_.linux_rfcomm_device = val;

    val = extractJsonString(content, "name");
    if (!val.empty()) config_.user_name = val;

    val = extractJsonString(content, "preferred_language");
    if (!val.empty()) config_.preferred_language = val;

    val = extractJsonString(content, "assistant_name");
    if (!val.empty()) config_.assistant_name = val;

    val = extractJsonString(content, "personality");
    if (!val.empty()) config_.personality = val;

    size_t port_pos = content.find("\"server_port\"");
    if (port_pos != std::string::npos) {
        size_t colon = content.find(':', port_pos);
        if (colon != std::string::npos) {
            int parsed = std::atoi(content.c_str() + colon + 1);
            if (parsed > 1024 && parsed < 65535) config_.server_port = parsed;
        }
    }

    return true;
}

void MemoryManager::saveConfigFile() {
    std::ofstream out(config_path_);
    if (!out.is_open()) return;
    out << "{\n"
        << "  \"gemini_api_key\": \"" << escapeJson(config_.gemini_api_key) << "\",\n"
        << "  \"gemini_model\": \"" << escapeJson(config_.gemini_model) << "\",\n"
        << "  \"server_port\": " << config_.server_port << ",\n"
        << "  \"bluetooth\": {\n"
        << "    \"enabled\": " << (config_.bluetooth_enabled ? "true" : "false") << ",\n"
        << "    \"phone_name\": \"" << escapeJson(config_.phone_name) << "\",\n"
        << "    \"phone_mac_address\": \"" << escapeJson(config_.phone_mac_address) << "\",\n"
        << "    \"windows_com_port\": \"" << escapeJson(config_.windows_com_port) << "\",\n"
        << "    \"linux_rfcomm_device\": \"" << escapeJson(config_.linux_rfcomm_device) << "\",\n"
        << "    \"baud_rate\": " << config_.baud_rate << ",\n"
        << "    \"auto_reconnect_seconds\": " << config_.auto_reconnect_seconds << "\n"
        << "  },\n"
        << "  \"user_profile\": {\n"
        << "    \"name\": \"" << escapeJson(config_.user_name) << "\",\n"
        << "    \"preferred_language\": \"" << escapeJson(config_.preferred_language) << "\",\n"
        << "    \"assistant_name\": \"" << escapeJson(config_.assistant_name) << "\",\n"
        << "    \"personality\": \"" << escapeJson(config_.personality) << "\"\n"
        << "  }\n"
        << "}\n";
}

bool MemoryManager::saveApiKeyAndProfile(const std::string& api_key,
                                         const std::string& user_name,
                                         const std::string& language,
                                         const std::string& bt_port) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!api_key.empty()) config_.gemini_api_key = api_key;
    if (!user_name.empty()) config_.user_name = user_name;
    if (!language.empty()) config_.preferred_language = language;
#ifdef _WIN32
    if (!bt_port.empty()) config_.windows_com_port = bt_port;
#else
    if (!bt_port.empty()) config_.linux_rfcomm_device = bt_port;
#endif
    saveConfigFile();
    return true;
}

JarvisConfig MemoryManager::getConfig() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return config_;
}

void MemoryManager::loadHabits() {
    std::lock_guard<std::mutex> lock(mutex_);
    habits_.clear();
    std::ifstream in(memory_path_);
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty()) habits_.push_back(line);
    }
}

void MemoryManager::addHabit(const std::string& habit) {
    if (habit.empty()) return;
    std::lock_guard<std::mutex> lock(mutex_);
    habits_.push_back(habit);
    std::ofstream out(memory_path_, std::ios::app);
    if (out.is_open()) out << habit << "\n";
}

std::vector<std::string> MemoryManager::getHabits() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return habits_;
}

void MemoryManager::addChatTurn(const std::string& role, const std::string& text) {
    std::lock_guard<std::mutex> lock(mutex_);
    history_.push_back({role, text});
    if (history_.size() > 30) {
        history_.erase(history_.begin());
    }
}

std::vector<ChatMessage> MemoryManager::getRecentHistory(size_t max_turns) const {
    std::lock_guard<std::mutex> lock(mutex_);
    if (history_.size() <= max_turns) return history_;
    return std::vector<ChatMessage>(history_.end() - max_turns, history_.end());
}

std::string MemoryManager::buildSystemPrompt(bool bt_connected) const {
    std::lock_guard<std::mutex> lock(mutex_);
    std::ostringstream os;
    os << "You are " << config_.assistant_name << ", a personal JARVIS-style AI assistant for "
       << config_.user_name << ". " << config_.personality << "\n"
       << "Preferred language: " << config_.preferred_language << " (respond naturally in Gujarati if the user speaks Gujarati).\n"
       << "Phone Bluetooth Bridge Status: " << (bt_connected ? "CONNECTED" : "DISCONNECTED") << ".\n"
       << "If the user asks to control their phone (e.g. open app, flashlight, status, call), "
       << "include a command tag on a new line ONLY when requested:\n"
       << "  [PHONE_CMD:FLASH_ON]\n"
       << "  [PHONE_CMD:FLASH_OFF]\n"
       << "  [PHONE_CMD:STATUS]\n"
       << "  [PHONE_CMD:OPEN_APP:<app_name>]\n"
       << "  [PHONE_CMD:CALL:<number>]\n"
       << "Always confirm before sensitive actions like calls or deleting data.\n";

    if (!habits_.empty()) {
        os << "Saved User Habits & Memory:\n";
        for (const auto& h : habits_) {
            os << "- " << h << "\n";
        }
    }
    return os.str();
}
