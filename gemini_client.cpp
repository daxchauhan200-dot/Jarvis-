#include "gemini_client.hpp"
#include <fstream>
#include <sstream>
#include <cstdio>
#include <cstdlib>

std::string GeminiClient::extractReplyText(const std::string& raw_json) const {
    // Check for API error first
    if (raw_json.find("\"error\"") != std::string::npos &&
        raw_json.find("\"candidates\"") == std::string::npos) {
        std::string err_msg = MemoryManager::extractJsonString(raw_json, "message");
        if (!err_msg.empty()) return "API Error: " + err_msg;
        return "API Error: " + raw_json.substr(0, 300);
    }

    // Extract first "text" inside "candidates" -> "content" -> "parts"
    size_t cand = raw_json.find("\"candidates\"");
    if (cand == std::string::npos) {
        return "Sorry, Gemini returned an unexpected response.";
    }
    return MemoryManager::extractJsonString(raw_json.substr(cand), "text");
}

std::string GeminiClient::sendMessage(const std::string& user_message,
                                      MemoryManager& memory,
                                      bool bt_connected) {
    JarvisConfig cfg = memory.getConfig();
    if (cfg.gemini_api_key.empty() || cfg.gemini_api_key == "YOUR_GEMINI_API_KEY_HERE") {
        return "⚠️ Gemini API Key હજી સેટ નથી! કૃપા કરીને config.json માં 'gemini_api_key' ઉમેરો અથવા ઉપરના ⚙️ Settings બટનમાં તમારી Key નાખો.";
    }

    // Save user message into recent history
    memory.addChatTurn("user", user_message);

    // Build Gemini JSON payload
    std::string system_prompt = memory.buildSystemPrompt(bt_connected);
    auto history = memory.getRecentHistory(10);

    std::ostringstream payload;
    payload << "{\n"
            << "  \"system_instruction\": {\n"
            << "    \"parts\": [{\"text\": \"" << MemoryManager::escapeJson(system_prompt) << "\"}]\n"
            << "  },\n"
            << "  \"contents\": [\n";

    for (size_t i = 0; i < history.size(); ++i) {
        payload << "    {\"role\": \"" << history[i].role << "\", "
                << "\"parts\": [{\"text\": \"" << MemoryManager::escapeJson(history[i].text) << "\"}]}";
        if (i + 1 < history.size()) payload << ",";
        payload << "\n";
    }

    payload << "  ]\n}\n";

    const std::string req_file = "tmp_gemini_req.json";
    const std::string res_file = "tmp_gemini_res.json";

    {
        std::ofstream out(req_file, std::ios::binary);
        out << payload.str();
    }

    std::string url = "https://generativelanguage.googleapis.com/v1beta/models/"
                    + cfg.gemini_model + ":generateContent?key=" + cfg.gemini_api_key;

    std::string cmd;
#ifdef _WIN32
    cmd = "curl.exe -s -X POST -H \"Content-Type: application/json\" --data-binary @"
        + req_file + " \"" + url + "\" -o " + res_file;
#else
    cmd = "curl -s -X POST -H \"Content-Type: application/json\" --data-binary @"
        + req_file + " \"" + url + "\" -o " + res_file;
#endif

    int rc = std::system(cmd.c_str());
    if (rc != 0) {
        std::remove(req_file.c_str());
        return "⚠️ ઇન્ટરનેટ અથવા curl એરર આવી. કૃપા કરીને ચકાસો કે curl ઇન્સ્ટોલ છે અને ઇન્ટરનેટ ચાલુ છે.";
    }

    std::ifstream in(res_file, std::ios::binary);
    std::stringstream ss;
    ss << in.rdbuf();
    std::string raw_response = ss.str();

    std::remove(req_file.c_str());
    std::remove(res_file.c_str());

    std::string reply = extractReplyText(raw_response);
    if (reply.empty()) {
        reply = "Sorry, empty response received from Gemini.";
    } else {
        memory.addChatTurn("model", reply);
    }
    return reply;
}
