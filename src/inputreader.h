#pragma once

#include <atomic>
#include <thread>
#include <vector>
#include <string>
#include <functional>

class InputReader {
public:
    InputReader();
    ~InputReader();

    InputReader(const InputReader&) = delete;
    InputReader& operator=(const InputReader&) = delete;

    bool start();
    void stop();
    bool isRunning() const { return running_.load(); }

    bool isLeftHeld() const { return leftHeld_.load(); }
    bool isToggleActive() const { return toggleActive_.load(); }

    const std::vector<std::string>& deviceNames() const { return deviceNames_; }

    // Called from the reader thread whenever leftHeld or toggleActive changes.
    // Implementations should be quick and thread-safe.
    std::function<void()> onStateChange;

private:
    void run();

    std::atomic<bool> leftHeld_{false};
    std::atomic<bool> toggleActive_{false};
    std::atomic<bool> stopFlag_{false};
    std::atomic<bool> running_{false};
    std::thread thread_;
    int wakeFd_ = -1;
    std::vector<int> deviceFds_;
    std::vector<std::string> deviceNames_;
};
