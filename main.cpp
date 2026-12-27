#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <cstring>
#include <csignal>

#include "memory_manager.hpp"
#include "bluetooth_bridge.hpp"
#include "gemini_client.hpp"

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
using SocketType = SOCKET;
#define CLOSE_SOCKET closesocket
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
using SocketType = int;
#define INVALID_SOCKET (-1)
#define CLOSE_SOCKET close
#endif

static bool g_running = true;

void handleSignal(int) {
    g_running = false;
}

std::string readFileContent(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in.is_open()) return "";
    std::stringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

void sendHttpResponse(SocketType client, const std::string& status,
                      const std::string& content_type, const std::string& body) {
    std::ostringstream res;
    res << "HTTP/1.1 " << status << "\r\n"
        << "Content-Type: " << content_type << "\r\n"
        << "Content-Length: " << body.size() << "\r\n"
        << "Access-Control-Allow-Origin: *\r\n"
        << "Connection: close\r\n\r\n"
        << body;
    std::string raw = res.str();
    send(client, raw.c_str(), static_cast<int>(raw.size()), 0);
}

std::string readFullHttpRequest(SocketType client) {
    std::string req;
    char buf[4096];
    int n = recv(client, buf, sizeof(buf) - 1, 0);
    if (n <= 0) return "";
    req.append(buf, n);

    size_t header_end = req.find("\r\n\r\n");
    if (header_end == std::string::npos) return req;

    size_t content_len = 0;
    size_t cl_pos = req.find("Content-Length:");
    if (cl_pos == std::string::npos) cl_pos = req.find("content-length:");
    if (cl_pos != std::string::npos && cl_pos < header_end) {
        content_len = static_cast<size_t>(std::atoi(req.c_str() + cl_pos + 15));
    }

    size_t body_received = req.size() - (header_end + 4);
    while (body_received < content_len) {
        n = recv(client, buf, sizeof(buf) - 1, 0);
        if (n <= 0) break;
        req.append(buf, n);
        body_received += n;
    }
    return req;
}

std::string extractBody(const std::string& req) {
    size_t pos = req.find("\r\n\r\n");
    if (pos == std::string::npos) return "";
    return req.substr(pos + 4);
}

void processPhoneCommands(const std::string& reply, BluetoothBridge& bt) {
    const std::string tag = "[PHONE_CMD:";
    size_t pos = 0;
    while ((pos = reply.find(tag, pos)) != std::string::npos) {
        size_t end = reply.find(']', pos);
        if (end == std::string::npos) break;
        std::string cmd = reply.substr(pos + tag.size(), end - (pos + tag.size()));
        if (bt.isConnected()) {
            bt.sendCommand(cmd);
            std::cout << "[JARVIS -> Phone] Sent: " << cmd << std::endl;
        } else {
            std::cout << "[JARVIS -> Phone] Skipped (Bluetooth disconnected): " << cmd << std::endl;
        }
        pos = end + 1;
    }
}

int main() {
    std::signal(SIGINT, handleSignal);

#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        std::cerr << "WSAStartup failed.\n";
        return 1;
    }
#endif

    MemoryManager memory("config.json", "jarvis_memory.txt");
    JarvisConfig cfg = memory.getConfig();

    BluetoothBridge bt;
    if (cfg.bluetooth_enabled) {
#ifdef _WIN32
        bt.start(cfg.windows_com_port, cfg.auto_reconnect_seconds);
#else
        bt.start(cfg.linux_rfcomm_device, cfg.auto_reconnect_seconds);
#endif
    }

    GeminiClient gemini;

    SocketType server = socket(AF_INET, SOCK_STREAM, 0);
    if (server == INVALID_SOCKET) {
        std::cerr << "Failed to create socket.\n";
        return 1;
    }

    int opt = 1;
    setsockopt(server, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&opt), sizeof(opt));

    sockaddr_in addr;
    std::memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(static_cast<unsigned short>(cfg.server_port));

    if (bind(server, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        std::cerr << "Failed to bind port " << cfg.server_port << "\n";
        CLOSE_SOCKET(server);
        return 1;
    }

    if (listen(server, 10) < 0) {
        std::cerr << "Listen failed.\n";
        CLOSE_SOCKET(server);
        return 1;
    }

    std::cout << "====================================================\n"
              << "  JARVIS C++ AI + Bluetooth Assistant Running!\n"
              << "  Open in browser: http://localhost:" << cfg.server_port << "\n"
              << "  API Key File:    config.json\n"
              << "  Bluetooth Port:  " << bt.getDevicePath() << "\n"
              << "====================================================\n";

    while (g_running) {
        sockaddr_in client_addr;
#ifdef _WIN32
        int client_len = sizeof(client_addr);
#else
        socklen_t client_len = sizeof(client_addr);
#endif
        SocketType client = accept(server, reinterpret_cast<sockaddr*>(&client_addr), &client_len);
        if (client == INVALID_SOCKET) continue;

        std::string req = readFullHttpRequest(client);
        if (req.empty()) {
            CLOSE_SOCKET(client);
            continue;
        }

        if (req.rfind("OPTIONS ", 0) == 0) {
            sendHttpResponse(client, "204 No Content", "text/plain", "");
        }
        else if (req.rfind("GET / ", 0) == 0 || req.rfind("GET /index.html", 0) == 0) {
            std::string html = readFileContent("index.html");
            if (html.empty()) {
                sendHttpResponse(client, "404 Not Found", "text/plain", "index.html not found");
            } else {
                sendHttpResponse(client, "200 OK", "text/html; charset=utf-8", html);
            }
        }
        else if (req.rfind("GET /api/status", 0) == 0) {
            JarvisConfig c = memory.getConfig();
            bool has_key = !c.gemini_api_key.empty() && c.gemini_api_key != "YOUR_GEMINI_API_KEY_HERE";
            std::ostringstream json;
            json << "{"
                 << "\"bluetooth_connected\":" << (bt.isConnected() ? "true" : "false") << ","
                 << "\"bluetooth_port\":\"" << MemoryManager::escapeJson(bt.getDevicePath()) << "\","
                 << "\"last_phone_msg\":\"" << MemoryManager::escapeJson(bt.getLastMessage()) << "\","
                 << "\"api_key_set\":" << (has_key ? "true" : "false") << ","
                 << "\"user_name\":\"" << MemoryManager::escapeJson(c.user_name) << "\","
                 << "\"language\":\"" << MemoryManager::escapeJson(c.preferred_language) << "\""
                 << "}";
            sendHttpResponse(client, "200 OK", "application/json; charset=utf-8", json.str());
        }
        else if (req.rfind("POST /api/chat", 0) == 0) {
            std::string body = extractBody(req);
            std::string user_msg = MemoryManager::extractJsonString(body, "message");
            if (user_msg.empty()) {
                sendHttpResponse(client, "400 Bad Request", "application/json", "{\"error\":\"Empty message\"}");
            } else {
                std::string reply = gemini.sendMessage(user_msg, memory, bt.isConnected());
                processPhoneCommands(reply, bt);
                std::string out = "{\"reply\":\"" + MemoryManager::escapeJson(reply) + "\"}";
                sendHttpResponse(client, "200 OK", "application/json; charset=utf-8", out);
            }
        }
        else if (req.rfind("POST /api/settings", 0) == 0) {
            std::string body = extractBody(req);
            std::string api_key = MemoryManager::extractJsonString(body, "gemini_api_key");
            std::string uname   = MemoryManager::extractJsonString(body, "user_name");
            std::string lang    = MemoryManager::extractJsonString(body, "language");
            std::string bt_port = MemoryManager::extractJsonString(body, "bt_port");
            memory.saveApiKeyAndProfile(api_key, uname, lang, bt_port);
            sendHttpResponse(client, "200 OK", "application/json; charset=utf-8", "{\"ok\":true}");
        }
        else if (req.rfind("POST /api/memory", 0) == 0) {
            std::string body = extractBody(req);
            std::string habit = MemoryManager::extractJsonString(body, "habit");
            memory.addHabit(habit);
            sendHttpResponse(client, "200 OK", "application/json; charset=utf-8", "{\"ok\":true}");
        }
        else if (req.rfind("POST /api/bluetooth/cmd", 0) == 0) {
            std::string body = extractBody(req);
            std::string cmd = MemoryManager::extractJsonString(body, "command");
            bool ok = bt.sendCommand(cmd);
            std::string out = std::string("{\"sent\":") + (ok ? "true" : "false") + "}";
            sendHttpResponse(client, "200 OK", "application/json; charset=utf-8", out);
        }
        else {
            sendHttpResponse(client, "404 Not Found", "text/plain", "Not Found");
        }

        CLOSE_SOCKET(client);
    }

    bt.stop();
    CLOSE_SOCKET(server);
#ifdef _WIN32
    WSACleanup();
#endif
    return 0;
}
