/*
 * SPDX-FileCopyrightText: The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

#include <aidl/android/hardware/power/BnPower.h>
#include <android-base/file.h>
#include <android-base/logging.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <unistd.h>

#define TP_GESTURE_NODE "/proc/tp_gesture"

#define TOUCH_DEV_PATH "/dev/xiaomi-touch"
#define TOUCH_MAGIC 0x54
#define COMMON_DATA_CMD 0
#define SELECT_TOUCH_ID 3
#define SET_CUR_VALUE 0
#define TOUCH_DOUBLETAP_MODE 14
#define TOUCH_ID 0
#define CMD_DATA_BUF_SIZE 128

typedef struct {
    int8_t touch_id;
    uint8_t cmd;
    uint16_t mode;
    uint16_t data_len;
    int32_t data_buf[CMD_DATA_BUF_SIZE];
} touch_data;

#define TOUCH_IOC_COMMON_DATA _IOWR(TOUCH_MAGIC, COMMON_DATA_CMD, touch_data)
#define TOUCH_IOC_SELECT_TOUCH_ID _IOC(_IOC_WRITE, TOUCH_MAGIC, SELECT_TOUCH_ID, 0)

namespace aidl {
namespace android {
namespace hardware {
namespace power {
namespace impl {

using ::aidl::android::hardware::power::Mode;

static bool setXiaomiTouchMode(uint16_t mode, bool enabled) {
    int fd = open(TOUCH_DEV_PATH, O_RDWR);
    if (fd < 0) {
        PLOG(ERROR) << "Failed to open " << TOUCH_DEV_PATH;
        return false;
    }

    if (ioctl(fd, TOUCH_IOC_SELECT_TOUCH_ID, TOUCH_ID) < 0) {
        PLOG(ERROR) << "Failed to select touch ID " << TOUCH_ID;
        close(fd);
        return false;
    }

    touch_data data = {};
    data.touch_id = TOUCH_ID;
    data.cmd = SET_CUR_VALUE;
    data.mode = mode;
    data.data_len = 1;
    data.data_buf[0] = enabled ? 1 : 0;

    if (ioctl(fd, TOUCH_IOC_COMMON_DATA, &data) < 0) {
        PLOG(ERROR) << "Failed to set touch mode " << mode << " to " << enabled;
        close(fd);
        return false;
    }

    close(fd);
    return true;
}

bool isDeviceSpecificModeSupported(Mode type, bool* _aidl_return) {
    switch (type) {
        case Mode::DOUBLE_TAP_TO_WAKE:
            *_aidl_return = true;
            return true;
        default:
            return false;
    }
}

bool setDeviceSpecificMode(Mode type, bool enabled) {
    switch (type) {
        case Mode::DOUBLE_TAP_TO_WAKE:
            if (access(TP_GESTURE_NODE, F_OK) == 0) {
                if (!::android::base::WriteStringToFile(enabled ? "1" : "0", TP_GESTURE_NODE,
                                                        true)) {
                    PLOG(ERROR) << "Failed to update " << TP_GESTURE_NODE;
                }
                return true;
            }
            setXiaomiTouchMode(TOUCH_DOUBLETAP_MODE, enabled);
            return true;
        default:
            return false;
    }
}

}  // namespace impl
}  // namespace power
}  // namespace hardware
}  // namespace android
}  // namespace aidl
