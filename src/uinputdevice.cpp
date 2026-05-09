#include "uinputdevice.h"

#include <linux/uinput.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <cstring>
#include <cerrno>

UinputDevice::UinputDevice() : fd_(-1) {}

UinputDevice::~UinputDevice() { close(); }

bool UinputDevice::open() {
    if (fd_ >= 0) return true;

    fd_ = ::open("/dev/uinput", O_WRONLY | O_NONBLOCK);
    if (fd_ < 0) return false;

    auto fail = [this]() {
        int err = errno;
        ::close(fd_);
        fd_ = -1;
        errno = err;
        return false;
    };

    if (ioctl(fd_, UI_SET_EVBIT, EV_KEY) < 0) return fail();
    if (ioctl(fd_, UI_SET_KEYBIT, BTN_LEFT) < 0) return fail();
    if (ioctl(fd_, UI_SET_EVBIT, EV_SYN) < 0) return fail();

    struct uinput_setup usetup{};
    usetup.id.bustype = BUS_USB;
    usetup.id.vendor = 0x1234;
    usetup.id.product = 0x5678;
    usetup.id.version = 1;
    std::strncpy(usetup.name, DEVICE_NAME, UINPUT_MAX_NAME_SIZE - 1);

    if (ioctl(fd_, UI_DEV_SETUP, &usetup) < 0) return fail();
    if (ioctl(fd_, UI_DEV_CREATE) < 0) return fail();

    return true;
}

void UinputDevice::close() {
    if (fd_ >= 0) {
        ioctl(fd_, UI_DEV_DESTROY);
        ::close(fd_);
        fd_ = -1;
    }
}

static void emitEvent(int fd, int type, int code, int val) {
    struct input_event ie{};
    ie.type = static_cast<__u16>(type);
    ie.code = static_cast<__u16>(code);
    ie.value = val;
    (void)write(fd, &ie, sizeof(ie));
}

void UinputDevice::pressLeft() {
    if (fd_ < 0) return;
    emitEvent(fd_, EV_KEY, BTN_LEFT, 1);
    emitEvent(fd_, EV_SYN, SYN_REPORT, 0);
}

void UinputDevice::releaseLeft() {
    if (fd_ < 0) return;
    emitEvent(fd_, EV_KEY, BTN_LEFT, 0);
    emitEvent(fd_, EV_SYN, SYN_REPORT, 0);
}
