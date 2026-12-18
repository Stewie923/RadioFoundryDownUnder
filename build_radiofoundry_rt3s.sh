#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 The RadioFoundry Authors

set -euo pipefail

cd "$(dirname "$(realpath "$0")")"

export RFOUNDRY_ENGINE=docker
. tools/docker/toolchains/common.sh

# The 5 W Retevis RT3S shares the MD-UV380 firmware.
BOARD="mduv380"
IMAGE="ghcr.io/radiofoundry/rfoundry-arm-gcc15:latest${SUFFIX}"
BUILD_OPTIONS=(
    BOARD="$BOARD"
    CONFIG_P25=y CONFIG_P25_TRUNK=y CONFIG_P25_DISCOVERY=y
    CONFIG_POCSAG=y CONFIG_PAGER_TRIGGER=y
    # These enable CONFIG_AIR_RAW, which pager transmission requires.
    CONFIG_HOSTLINK=y CONFIG_DEBUGLINK=y CONFIG_BENCH_DIAG=y
    CONFIG_PAGER_TX=y
    CONFIG_WATERFALL=y CONFIG_SYSTEM_STATS=y CONFIG_SMARTSCAN=y
    # Leave room for paging and discovery in the RT3S flash and RAM.
    CONFIG_USB_NETWORK=n
)

# The toolchain runner pulls the Arm image on first use.
# Print firmware configuration
echo "Checking firmware configuration..."

tools/docker/toolchains/run.sh \
    "$IMAGE" \
    make "${BUILD_OPTIONS[@]}" print-config

# Build firmware
echo "Building firmware for $BOARD..."

tools/docker/toolchains/run.sh \
    "$IMAGE" \
    make "${BUILD_OPTIONS[@]}" "$@"

echo "Firmware build completed successfully."
