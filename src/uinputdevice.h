#pragma once

class UinputDevice {
public:
    UinputDevice();
    ~UinputDevice();

    UinputDevice(const UinputDevice&) = delete;
    UinputDevice& operator=(const UinputDevice&) = delete;

    bool open();
    void close();
    bool isOpen() const { return fd_ >= 0; }

    void pressLeft();
    void releaseLeft();

    static constexpr const char* DEVICE_NAME = "clicker-linux-virtual";

private:
    int fd_;
};
