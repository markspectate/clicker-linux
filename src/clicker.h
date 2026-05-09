#pragma once

#include <atomic>
#include <thread>
#include <mutex>
#include <condition_variable>

class InputReader;
class UinputDevice;

class Clicker {
public:
    Clicker(InputReader& reader, UinputDevice& uinput);
    ~Clicker();

    Clicker(const Clicker&) = delete;
    Clicker& operator=(const Clicker&) = delete;

    void start();
    void stop();

    void setCpsRange(double minCps, double maxCps);

    // Wakes the worker so it re-evaluates state immediately.
    // Call this whenever leftHeld or toggleActive changes.
    void notifyStateChange();

private:
    void run();
    bool shouldClick() const;

    InputReader& reader_;
    UinputDevice& uinput_;

    std::atomic<double> minCps_{14.0};
    std::atomic<double> maxCps_{19.0};

    std::atomic<bool> stopFlag_{false};
    std::atomic<bool> running_{false};
    std::thread thread_;

    std::mutex mtx_;
    std::condition_variable cv_;
};
