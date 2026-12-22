/* Host unit tests for foreign_device.c: registration timing and BBMD answers. */
#include "foreign_device.h"

#include <stdio.h>
#include <string.h>

#define S INT64_C(1000000)

static int failures;

#define CHECK(condition)                                                                                               \
    do {                                                                                                               \
        if (!(condition)) {                                                                                            \
            fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #condition);                                            \
            failures++;                                                                                                \
        }                                                                                                              \
    } while (0)

static void test_register_and_renew(void) {
    ForeignDevice fd;
    foreign_device_start(&fd, 60, 0);
    CHECK(foreign_device_due(&fd, 0));
    CHECK(!foreign_device_due(&fd, 1 * S));
    CHECK(fd.state == FD_REGISTERING);
    foreign_device_result(&fd, 0x0000, 1 * S);
    CHECK(fd.state == FD_REGISTERED);
    CHECK(!foreign_device_due(&fd, 30 * S));
    CHECK(foreign_device_due(&fd, 31 * S));
    CHECK(fd.state == FD_REGISTERED);
    foreign_device_result(&fd, 0x0000, 31 * S);
    CHECK(!foreign_device_due(&fd, 60 * S));
    CHECK(fd.state == FD_REGISTERED);
}

static void test_no_answer(void) {
    ForeignDevice fd;
    foreign_device_start(&fd, 60, 0);
    CHECK(foreign_device_due(&fd, 0));
    CHECK(foreign_device_due(&fd, 10 * S));
    CHECK(fd.state == FD_NO_ANSWER);
    foreign_device_result(&fd, 0x0000, 11 * S);
    CHECK(fd.state == FD_REGISTERED);

    /* The BBMD goes away: renewals repeat, then the registration expires. */
    CHECK(foreign_device_due(&fd, 41 * S));
    CHECK(foreign_device_due(&fd, 51 * S));
    CHECK(fd.state == FD_REGISTERED);
    CHECK(foreign_device_due(&fd, 71 * S));
    CHECK(fd.state == FD_NO_ANSWER);
}

static void test_refused_and_lost(void) {
    ForeignDevice fd;
    foreign_device_start(&fd, 60, 0);
    CHECK(foreign_device_due(&fd, 0));
    foreign_device_result(&fd, 0x0030, 1 * S);
    CHECK(fd.state == FD_REFUSED);
    CHECK(!foreign_device_due(&fd, 60 * S));
    CHECK(foreign_device_due(&fd, 61 * S));
    foreign_device_result(&fd, 0x0000, 62 * S);
    CHECK(fd.state == FD_REGISTERED);

    /* A restarted BBMD refuses broadcasts: register again at once. */
    foreign_device_result(&fd, 0x0060, 63 * S);
    CHECK(fd.state == FD_REGISTERING);
    CHECK(foreign_device_due(&fd, 63 * S));

    /* An answer nobody asked for does not count as a registration. */
    foreign_device_start(&fd, 60, 0);
    foreign_device_result(&fd, 0x0000, 0);
    CHECK(fd.state == FD_REGISTERING);
}

static void test_off_and_lifetime(void) {
    ForeignDevice fd = {0};
    CHECK(!foreign_device_due(&fd, 100 * S));
    foreign_device_result(&fd, 0x0000, 100 * S);
    CHECK(fd.state == FD_OFF);
    CHECK(strcmp(foreign_device_state_name(FD_OFF), "off") == 0);
    foreign_device_start(&fd, 1, 0);
    CHECK(fd.lifetime == BBMD_LIFETIME_MIN);
}

/* A BBMD that forgot the device without a word hears from it in 5 minutes. */
static void test_long_lifetime_renews_every_5_minutes(void) {
    ForeignDevice fd;
    foreign_device_start(&fd, 65535, 0);
    CHECK(foreign_device_due(&fd, 0));
    foreign_device_result(&fd, 0x0000, 1 * S);
    CHECK(!foreign_device_due(&fd, 300 * S));
    CHECK(foreign_device_due(&fd, 301 * S));
    CHECK(fd.lifetime == 65535);
}

static void test_addresses(void) {
    static const char *const bad[] = {
        "",          "bbmd.example.com", "10.0.0",    "10.0.0.256",      "0.0.0.0",
        "127.0.0.1", "224.0.0.1",        "10.0.0.5 ", "255.255.255.255", "10.0.0.5:47808"};
    uint8_t out[4];
    CHECK(parse_host_ipv4("10.20.0.5", out) && out[0] == 10 && out[1] == 20 && out[2] == 0 && out[3] == 5);
    CHECK(!parse_host_ipv4(NULL, out));
    for (size_t i = 0; i < sizeof(bad) / sizeof(bad[0]); i++)
        CHECK(!parse_host_ipv4(bad[i], out));
}

int main(void) {
    test_register_and_renew();
    test_no_answer();
    test_refused_and_lost();
    test_off_and_lifetime();
    test_long_lifetime_renews_every_5_minutes();
    test_addresses();
    if (!failures)
        puts("foreign device tests passed");
    return failures != 0;
}
