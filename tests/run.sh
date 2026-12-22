#!/bin/sh
# Host unit tests: object declarations and event value conversion, and
# foreign device registration.
set -eu
cd "$(dirname "$0")/.."
cc=${CC:-cc}
"$cc" -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined -Iapp \
	-o /tmp/objects_config_test tests/objects_config_test.c app/objects_config.c app/cJSON.c -lm
/tmp/objects_config_test
"$cc" -std=c11 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -Werror -fsanitize=address,undefined -Iapp \
	-o /tmp/foreign_device_test tests/foreign_device_test.c app/foreign_device.c
/tmp/foreign_device_test
