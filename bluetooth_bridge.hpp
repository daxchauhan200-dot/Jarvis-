#ifndef BLUETOOTH_BRIDGE_HPP
#define BLUETOOTH_BRIDGE_HPP

#include <string>
#include <atomic>
#include <thread>
#include <mutex>

class BluetoothBridge {
public:
    BluetoothBridge();
    ~BluetoothBridge();

    void start(const std::string& port_or_device, int reconnect_seconds = 5);
    void stop();

    bool isConnected() const;
    std::string getDevicePath() const;
    std::string getLastMessage() const;

    bool sendCommand(const std::string& command);

private:
    std::string device_path_;
    int reconnect_seconds_ = 5;
    std::atomic<bool> running_{false};
    std::atomic<bool> connected_{false};
    std::thread worker_;
    mutable std::mutex io_mutex_;
    std::string last_message_;

#ifdef _WIN32
    void* handle_ = nullptr; // HANDLE
#else
    int fd_ = -1;
#endif

    void monitorLoop();
    bool tryOpen();
    void closeHandle();
    void pollIncoming();
};

#endif
