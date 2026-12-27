#include "bluetooth_bridge.hpp"
#include <iostream>
#include <chrono>

#ifdef _WIN32
#include <windows.h>
#else
#include <fcntl.h>
#include <unistd.h>
#include <termios.h>
#include <cstring>
#endif

BluetoothBridge::BluetoothBridge() {}

BluetoothBridge::~BluetoothBridge() {
    stop();
}

void BluetoothBridge::start(const std::string& port_or_device, int reconnect_seconds) {
    device_path_ = port_or_device;
    reconnect_seconds_ = reconnect_seconds > 0 ? reconnect_seconds : 5;
    running_ = true;
    worker_ = std::thread(&BluetoothBridge::monitorLoop, this);
}

void BluetoothBridge::stop() {
    running_ = false;
    if (worker_.joinable()) {
        worker_.join();
    }
    closeHandle();
}

bool BluetoothBridge::isConnected() const {
    return connected_.load();
}

std::string BluetoothBridge::getDevicePath() const {
    std::lock_guard<std::mutex> lock(io_mutex_);
    return device_path_;
}

std::string BluetoothBridge::getLastMessage() const {
    std::lock_guard<std::mutex> lock(io_mutex_);
    return last_message_;
}

bool BluetoothBridge::tryOpen() {
    std::lock_guard<std::mutex> lock(io_mutex_);
    if (device_path_.empty()) return false;

#ifdef _WIN32
    std::string full_port = "\\\\.\\" + device_path_;
    HANDLE h = CreateFileA(
        full_port.c_str(),
        GENERIC_READ | GENERIC_WRITE,
        0,
        NULL,
        OPEN_EXISTING,
        0,
        NULL
    );
    if (h == INVALID_HANDLE_VALUE) {
        return false;
    }
    DCB dcb = {0};
    dcb.DCBlength = sizeof(dcb);
    if (GetCommState(h, &dcb)) {
        dcb.BaudRate = CBR_9600;
        dcb.ByteSize = 8;
        dcb.StopBits = ONESTOPBIT;
        dcb.Parity = NOPARITY;
        SetCommState(h, &dcb);
    }
    COMMTIMEOUTS timeouts = {0};
    timeouts.ReadIntervalTimeout = 50;
    timeouts.ReadTotalTimeoutConstant = 50;
    timeouts.WriteTotalTimeoutConstant = 50;
    SetCommTimeouts(h, &timeouts);
    handle_ = h;
    connected_ = true;
    return true;
#else
    int fd = open(device_path_.c_str(), O_RDWR | O_NOCTTY | O_NONBLOCK);
    if (fd < 0) return false;

    struct termios tty;
    std::memset(&tty, 0, sizeof(tty));
    if (tcgetattr(fd, &tty) == 0) {
        cfsetospeed(&tty, B9600);
        cfsetispeed(&tty, B9600);
        tty.c_cflag = (tty.c_cflag & ~CSIZE) | CS8;
        tty.c_cflag |= (CLOCAL | CREAD);
        tty.c_lflag = 0;
        tty.c_oflag = 0;
        tty.c_iflag = 0;
        tcsetattr(fd, TCSANOW, &tty);
    }
    fd_ = fd;
    connected_ = true;
    return true;
#endif
}

void BluetoothBridge::closeHandle() {
    std::lock_guard<std::mutex> lock(io_mutex_);
#ifdef _WIN32
    if (handle_ != nullptr) {
        CloseHandle(static_cast<HANDLE>(handle_));
        handle_ = nullptr;
    }
#else
    if (fd_ >= 0) {
        close(fd_);
        fd_ = -1;
    }
#endif
    connected_ = false;
}

void BluetoothBridge::pollIncoming() {
    std::lock_guard<std::mutex> lock(io_mutex_);
    char buf[512];
#ifdef _WIN32
    if (!handle_) return;
    DWORD bytes_read = 0;
    if (ReadFile(static_cast<HANDLE>(handle_), buf, sizeof(buf) - 1, &bytes_read, NULL) && bytes_read > 0) {
        buf[bytes_read] = '\0';
        last_message_ = std::string(buf);
        std::cout << "[BT Phone] " << last_message_ << std::endl;
    }
#else
    if (fd_ < 0) return;
    ssize_t n = read(fd_, buf, sizeof(buf) - 1);
    if (n > 0) {
        buf[n] = '\0';
        last_message_ = std::string(buf);
        std::cout << "[BT Phone] " << last_message_ << std::endl;
    }
#endif
}

bool BluetoothBridge::sendCommand(const std::string& command) {
    std::lock_guard<std::mutex> lock(io_mutex_);
    std::string payload = command + "\n";

#ifdef _WIN32
    if (!handle_) return false;
    DWORD written = 0;
    if (!WriteFile(static_cast<HANDLE>(handle_), payload.c_str(),
                   static_cast<DWORD>(payload.size()), &written, NULL)) {
        connected_ = false;
        CloseHandle(static_cast<HANDLE>(handle_));
        handle_ = nullptr;
        return false;
    }
    return written == payload.size();
#else
    if (fd_ < 0) return false;
    ssize_t written = write(fd_, payload.c_str(), payload.size());
    if (written < 0) {
        connected_ = false;
        close(fd_);
        fd_ = -1;
        return false;
    }
    return static_cast<size_t>(written) == payload.size();
#endif
}

void BluetoothBridge::monitorLoop() {
    while (running_) {
        if (!connected_) {
            if (tryOpen()) {
                std::cout << "[Bluetooth] Phone connected on " << device_path_ << std::endl;
            }
        } else {
            pollIncoming();
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(connected_ ? 250 : reconnect_seconds_ * 1000));
    }
}
