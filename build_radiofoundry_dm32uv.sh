#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 The RadioFoundry Authors

set -euo pipefail

cd "$(dirname "$(realpath "$0")")"

export RFOUNDRY_ENGINE=docker
. tools/docker/toolchains/common.sh

GCC_VERSION="14.2.0"
IMAGE="rfoundry/csky-gcc14:${GCC_VERSION}${SUFFIX}"
BOARD="dm32"
# Bench diagnostics and the debug link enable CONFIG_AIR_RAW for pager TX.
BUILD_OPTIONS=(BOARD="$BOARD" CONFIG_LANG_ES=n CONFIG_POCSAG=y CONFIG_P25_DISCOVERY=y CONFIG_BENCH_DIAG=y CONFIG_DEBUGLINK=y CONFIG_PAGER_TX=y)
if [[ ${1:-} == --ysf ]]; then
    shift
    # Keep SNMP, live web control, and the adaptive YSF receiver within the flash and RAM limits.
    BUILD_OPTIONS+=(BUILD=build/dm32-ysf CONFIG_YSF=y CONFIG_SNMP=y CONFIG_NET_WEBCTL=y
        CONFIG_PAGER_TRIGGER=y CONFIG_WATERFALL=y CONFIG_ACARS=n CONFIG_SYSTEM_STATS=y CONFIG_SMARTSCAN=y)
else
    BUILD_OPTIONS+=(CONFIG_YSF=n)
fi

# Check Docker is available
if ! docker info >/dev/null 2>&1; then
    echo "ERROR: Docker is not running or accessible."
    exit 1
fi

# Build the toolchain image if required
if ! have_image "$IMAGE"; then
    echo "Building C-SKY GCC toolchain image..."

    TAG="$IMAGE" \
        tools/docker/toolchains/build-csky-gcc.sh "$GCC_VERSION"
else
    echo "Using existing Docker image: $IMAGE"
fi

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
