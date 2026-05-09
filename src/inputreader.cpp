#include "inputreader.h"
#include "uinputdevice.h"

#include <linux/input.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/eventfd.h>
#include <poll.h>
#include <dirent.h>
#include <cstring>
#include <cerrno>
#include <cstdint>

namespace {

bool hasBit(const unsigned char* arr, int bit) {
    return (arr[bit / 8] & (1 << (bit % 8))) != 0;
}

} // namespace

InputReader::InputReader() = default;

InputReader::~InputReader() { stop(); }

bool InputReader::start() {
    if (running_.load()) return true;

    DIR* dir = opendir("/dev/input");
    if (!dir) return false;

    struct dirent* ent;
    while ((ent = readdir(dir)) != nullptr) {
        if (std::strncmp(ent->d_name, "event", 5) != 0) continue;

        std::string path = std::string("/dev/input/") + ent->d_name;
        int fd = ::open(path.c_str(), O_RDONLY | O_NONBLOCK);
        if (fd < 0) continue;

        char name[256] = {0};
        ioctl(fd, EVIOCGNAME(sizeof(name) - 1), name);

        // Skip our own virtual device to avoid feedback loops.
        if (std::strstr(name, UinputDevice::DEVICE_NAME) != nullptr) {
            ::close(fd);
            continue;
        }

        unsigned char keyBits[(KEY_MAX + 7) / 8] = {0};
        if (ioctl(fd, EVIOCGBIT(EV_KEY, sizeof(keyBits)), keyBits) < 0) {
            ::close(fd);
            continue;
        }

        const bool isMouse = hasBit(keyBits, BTN_LEFT);
        const bool isKeyboard = hasBit(keyBits, KEY_B);

        if (isMouse || isKeyboard) {
            deviceFds_.push_back(fd);
            deviceNames_.emplace_back(name);
        } else {
            ::close(fd);
        }
    }
    closedir(dir);

    if (deviceFds_.empty()) return false;

    wakeFd_ = eventfd(0, EFD_NONBLOCK | EFD_CLOEXEC);
    if (wakeFd_ < 0) {
        for (int fd : deviceFds_) ::close(fd);
        deviceFds_.clear();
        deviceNames_.clear();
        return false;
    }

    stopFlag_.store(false);
    running_.store(true);
    thread_ = std::thread(&InputReader::run, this);
    return true;
}

void InputReader::stop() {
    if (!running_.load() && !thread_.joinable()) return;

    stopFlag_.store(true);
    if (wakeFd_ >= 0) {
        uint64_t v = 1;
        (void)write(wakeFd_, &v, sizeof(v));
    }
    if (thread_.joinable()) thread_.join();

    for (int fd : deviceFds_) ::close(fd);
    deviceFds_.clear();
    deviceNames_.clear();

    if (wakeFd_ >= 0) {
        ::close(wakeFd_);
        wakeFd_ = -1;
    }
    running_.store(false);
}

void InputReader::run() {
    std::vector<pollfd> pfds;
    pfds.reserve(deviceFds_.size() + 1);
    for (int fd : deviceFds_) pfds.push_back({fd, POLLIN, 0});
    pfds.push_back({wakeFd_, POLLIN, 0});

    while (!stopFlag_.load()) {
        int n = poll(pfds.data(), pfds.size(), -1);
        if (n < 0) {
            if (errno == EINTR) continue;
            break;
        }

        bool changed = false;

        for (size_t i = 0; i < deviceFds_.size(); ++i) {
            if (!(pfds[i].revents & POLLIN)) continue;

            input_event ev[64];
            ssize_t r = read(deviceFds_[i], ev, sizeof(ev));
            if (r < static_cast<ssize_t>(sizeof(input_event))) continue;
            int count = static_cast<int>(r / sizeof(input_event));

            for (int j = 0; j < count; ++j) {
                if (ev[j].type != EV_KEY) continue;

                if (ev[j].code == BTN_LEFT) {
                    const bool held = (ev[j].value != 0);
                    const bool prev = leftHeld_.exchange(held);
                    if (prev != held) changed = true;
                } else if (ev[j].code == KEY_B && ev[j].value == 1) {
                    // Toggle on key down (ignore auto-repeat value==2).
                    toggleActive_.store(!toggleActive_.load());
                    changed = true;
                }
            }
        }

        if (pfds.back().revents & POLLIN) {
            uint64_t v;
            (void)read(wakeFd_, &v, sizeof(v));
        }

        if (changed && onStateChange) onStateChange();
    }
    running_.store(false);
}
