#ifndef MEMORY_MANAGER_HPP
#define MEMORY_MANAGER_HPP

#include <string>
#include <vector>
#include <mutex>

struct JarvisConfig {
    std::string gemini_api_key;
    std::string gemini_model = "gemini-2.5-flash";
    int server_port = 8080;

    bool bluetooth_enabled = true;
    std::string phone_name = "My_Android_Phone";
    std::string phone_mac_address = "00:00:00:00:00:00";
    std::string windows_com_port = "COM5";
    std::string linux_rfcomm_device = "/dev/rfcomm0";
    int baud_rate = 9600;
    int auto_reconnect_seconds = 5;

    std::string user_name = "Boss";
    std::string preferred_language = "Gujarati";
    std::string assistant_name = "JARVIS";
    std::string personality = "Smart, loyal, proactive, concise, responds naturally in Gujarati or English.";
};

struct ChatMessage {
    std::string role;   // "user" or "model"
    std::string text;
};

class MemoryManager {
public:
    explicit MemoryManager(const std::string& config_path = "config.json",
                           const std::string& memory_path = "jarvis_memory.txt");

    bool loadConfig();
    bool saveApiKeyAndProfile(const std::string& api_key,
                              const std::string& user_name,
                              const std::string& language,
                              const std::string& bt_port);

    JarvisConfig getConfig() const;

    void addHabit(const std::string& habit);
    std::vector<std::string> getHabits() const;

    void addChatTurn(const std::string& role, const std::string& text);
    std::vector<ChatMessage> getRecentHistory(size_t max_turns = 10) const;

    std::string buildSystemPrompt(bool bt_connected) const;

    static std::string escapeJson(const std::string& input);
    static std::string extractJsonString(const std::string& json, const std::string& key);

private:
    std::string config_path_;
    std::string memory_path_;
    mutable std::mutex mutex_;
    JarvisConfig config_;
    std::vector<std::string> habits_;
    std::vector<ChatMessage> history_;

    void loadHabits();
    void saveConfigFile();
};

#endif
