#include "foreign_device.h"

#include <arpa/inet.h>
#include <string.h>

#define SECOND_US INT64_C(1000000)
#define ANSWER_TIMEOUT_US (10 * SECOND_US)
#define REFUSED_RETRY_US (60 * SECOND_US)
/* A restarted BBMD forgets the device and says so only when the device
 * broadcasts, so this is how long the device can stay unreachable. */
#define RENEW_MAX_US (300 * SECOND_US)

/* BVLC result codes (Annex J.2.1). */
#define RESULT_SUCCESS 0x0000
#define RESULT_REGISTER_NAK 0x0030
#define RESULT_DISTRIBUTE_NAK 0x0060

void foreign_device_start(ForeignDevice *fd, uint16_t lifetime, int64_t now_us) {
    memset(fd, 0, sizeof(*fd));
    fd->state = FD_REGISTERING;
    fd->lifetime = lifetime < BBMD_LIFETIME_MIN ? BBMD_LIFETIME_MIN : lifetime;
    fd->next_us = now_us;
}

bool foreign_device_due(ForeignDevice *fd, int64_t now_us) {
    if (fd->state == FD_OFF)
        return false;
    if (fd->state == FD_REGISTERED && now_us >= fd->expires_us)
        fd->state = FD_NO_ANSWER;
    if (now_us < fd->next_us)
        return false;
    if (fd->waiting && fd->state != FD_REGISTERED)
        fd->state = FD_NO_ANSWER;
    fd->waiting = true;
    fd->next_us = now_us + ANSWER_TIMEOUT_US;
    return true;
}

void foreign_device_result(ForeignDevice *fd, uint16_t code, int64_t now_us) {
    if (fd->state == FD_OFF)
        return;
    if (code == RESULT_SUCCESS && fd->waiting) {
        fd->waiting = false;
        fd->state = FD_REGISTERED;
        /* Half the lifetime leaves room to repeat a lost registration. */
        int64_t renew_us = fd->lifetime * SECOND_US / 2;
        fd->next_us = now_us + (renew_us < RENEW_MAX_US ? renew_us : RENEW_MAX_US);
        fd->expires_us = now_us + fd->lifetime * SECOND_US;
    } else if (code == RESULT_REGISTER_NAK) {
        fd->waiting = false;
        fd->state = FD_REFUSED;
        fd->next_us = now_us + REFUSED_RETRY_US;
    } else if (code == RESULT_DISTRIBUTE_NAK && fd->state == FD_REGISTERED && !fd->waiting) {
        /* The BBMD lost the registration, for example after a restart. */
        fd->state = FD_REGISTERING;
        fd->next_us = now_us;
    }
}

const char *foreign_device_state_name(ForeignDeviceState state) {
    switch (state) {
    case FD_REGISTERING:
        return "registering";
    case FD_REGISTERED:
        return "registered";
    case FD_REFUSED:
        return "refused";
    case FD_NO_ANSWER:
        return "no answer";
    case FD_OFF:
        break;
    }
    return "off";
}

bool parse_host_ipv4(const char *text, uint8_t out[4]) {
    uint8_t address[4];
    if (!text || inet_pton(AF_INET, text, address) != 1)
        return false;
    if (address[0] == 0 || address[0] == 127 || address[0] >= 224)
        return false;
    memcpy(out, address, sizeof(address));
    return true;
}
