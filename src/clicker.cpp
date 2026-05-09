#include "clicker.h"
#include "inputreader.h"
#include "uinputdevice.h"

#include <random>
#include <chrono>
#include <algorithm>

Clicker::Clicker(InputReader& reader, UinputDevice& uinput)
    : reader_(reader), uinput_(uinput) {}

Clicker::~Clicker() { stop(); }

void Clicker::start() {
    if (running_.load()) return;
    stopFlag_.store(false);
    running_.store(true);
    thread_ = std::thread(&Clicker::run, this);
}

void Clicker::stop() {
    if (!running_.load() && !thread_.joinable()) return;
    stopFlag_.store(true);
    notifyStateChange();
    if (thread_.joinable()) thread_.join();
    running_.store(false);
}

void Clicker::setCpsRange(double minCps, double maxCps) {
    if (minCps < 1.0) minCps = 1.0;
    if (maxCps < minCps) maxCps = minCps;
    minCps_.store(minCps);
    maxCps_.store(maxCps);
}

void Clicker::notifyStateChange() {
    // Briefly take the lock to avoid the lost-wakeup race when the worker
    // is between predicate evaluation and entering wait.
    {
        std::lock_guard<std::mutex> lock(mtx_);
    }
    cv_.notify_all();
}

bool Clicker::shouldClick() const {
    return reader_.isToggleActive() && reader_.isLeftHeld();
}

void Clicker::run() {
    std::random_device rd;
    std::mt19937 rng(rd());

    while (!stopFlag_.load()) {
        // Wait until we should be clicking.
        {
            std::unique_lock<std::mutex> lock(mtx_);
            cv_.wait(lock, [this] {
                return stopFlag_.load() || shouldClick();
            });
        }
        if (stopFlag_.load()) break;
        if (!shouldClick()) continue;

        const double minC = minCps_.load();
        const double maxC = maxCps_.load();
        std::uniform_real_distribution<double> cpsDist(minC, maxC);
        const double cps = cpsDist(rng);
        const int totalUs = std::max(1000, static_cast<int>(1'000'000.0 / cps));

        // Press duration: short and randomized to look natural,
        // capped so we never hold longer than half the click period.
        std::uniform_int_distribution<int> pressDist(3000, 15000);
        int pressUs = pressDist(rng);
        if (pressUs > totalUs / 2) pressUs = totalUs / 2;
        if (pressUs < 1000) pressUs = 1000;
        const int gapUs = totalUs - pressUs;

        // Press
        uinput_.pressLeft();

        // Hold the press, but wake instantly if state changes.
        {
            std::unique_lock<std::mutex> lock(mtx_);
            cv_.wait_for(lock, std::chrono::microseconds(pressUs), [this] {
                return stopFlag_.load() || !shouldClick();
            });
        }

        // Always release, even if we were interrupted, so we never leave the
        // virtual button stuck pressed.
        uinput_.releaseLeft();

        if (stopFlag_.load()) break;
        if (!shouldClick()) continue;

        // Gap until the next click; interruptible.
        {
            std::unique_lock<std::mutex> lock(mtx_);
            cv_.wait_for(lock, std::chrono::microseconds(gapUs), [this] {
                return stopFlag_.load() || !shouldClick();
            });
        }
    }

    // Safety: ensure the virtual button is up on shutdown.
    uinput_.releaseLeft();
    running_.store(false);
}
