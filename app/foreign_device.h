/*
 * Foreign device registration (BACnet/IP Annex J.5): when to register with
 * the BBMD, and what its answers mean. No I/O here, so it is unit tested on
 * the host; bacnet_device.c sends and receives.
 */
#ifndef FOREIGN_DEVICE_H
#define FOREIGN_DEVICE_H

#include <stdbool.h>
#include <stdint.h>

#define BBMD_LIFETIME_MIN 30
#define BBMD_LIFETIME_MAX 65535

typedef enum {
    FD_OFF,         /* no BBMD configured */
    FD_REGISTERING, /* first registration sent, no answer yet */
    FD_REGISTERED,
    FD_REFUSED,   /* the BBMD refused the registration */
    FD_NO_ANSWER, /* the BBMD does not answer, or the registration expired */
} ForeignDeviceState;

typedef struct {
    ForeignDeviceState state;
    uint16_t lifetime;  /* seconds */
    bool waiting;       /* a registration was sent and not answered */
    int64_t next_us;    /* when to send the next registration */
    int64_t expires_us; /* when the BBMD may have dropped the registration */
} ForeignDevice;

void foreign_device_start(ForeignDevice *fd, uint16_t lifetime, int64_t now_us);

/* True when a registration must be sent now. Call about once a second. */
bool foreign_device_due(ForeignDevice *fd, int64_t now_us);

/* Handles a BVLC-Result from the BBMD. */
void foreign_device_result(ForeignDevice *fd, uint16_t code, int64_t now_us);

const char *foreign_device_state_name(ForeignDeviceState state);

/* Dotted IPv4 address of one host: no name, broadcast or multicast. */
bool parse_host_ipv4(const char *text, uint8_t out[4]);

#endif
