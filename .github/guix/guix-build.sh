#!/bin/bash
###############################################################################
#  Copyright (c) 2014-2026 libbitcoin developers (see COPYING).
###############################################################################
# Build one release binary in the pinned Guix container.
# usage: guix-build.sh <source> <output> <project> <program>
# environment: HOST, BASENAME, FLAGS, LINKFLAGS, OPTIONS, JOBS
# darwin also: SDK (directory of the extracted Apple SDK), DEPLOYMENT_TARGET
# windows also: SDK (directory holding msvc/ and sdk/ from Visual Studio)
set -euo pipefail

usage() {
    echo "usage: $0 <source> <output> <project> <program>" >&2
    echo "  source   Path to the source tree" >&2
    echo "  output   Path to the output directory" >&2
    echo "  project  Project name (e.g. libbitcoin-server)" >&2
    echo "  program  Program name (e.g. bs)" >&2
    exit 1
}

if [ "$#" -ne 4 ]; then
    usage
fi

SOURCE_ARG="$1"
OUTPUT_ARG="$2"
PROJECT="$3"
PROGRAM="$4"

if [ -z "${SOURCE_ARG}" ] || [ -z "${OUTPUT_ARG}" ] || [ -z "${PROJECT}" ] || [ -z "${PROGRAM}" ]; then
    echo "error: all arguments must be non-empty" >&2
    usage
fi

GUIX_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
SOURCE="$(realpath "${SOURCE_ARG}")"
OUTPUT="$(realpath -m "${OUTPUT_ARG}")"
mkdir -p "${OUTPUT}"

SHARE_SDK=()
case "${HOST}" in
    *-apple-darwin)    SHARE_SDK=( --expose="$(realpath "${SDK}")=/sdk" ) ;;
    *-pc-windows-msvc) SHARE_SDK=( --expose="$(realpath "${SDK}")=/winsdk" ) ;;
esac

export HOST
guix time-machine --channels="${GUIX_DIR}/channels.scm" -- \
    shell --container --pure --no-cwd --no-grafts \
        --load-path="${GUIX_DIR}" \
        --manifest="${GUIX_DIR}/manifest.scm" \
        --share="${SOURCE}=/distsrc" \
        --share="${OUTPUT}=/output" \
        --expose="${GUIX_DIR}=/guix" \
        "${SHARE_SDK[@]}" \
        -- env \
            HOST="${HOST}" \
            BASENAME="${BASENAME}" \
            PROJECT="${PROJECT}" \
            PROGRAM="${PROGRAM}" \
            FLAGS="${FLAGS:-}" \
            LINKFLAGS="${LINKFLAGS:-}" \
            OPTIONS="${OPTIONS:-}" \
            JOBS="${JOBS:-$(nproc)}" \
            DEPLOYMENT_TARGET="${DEPLOYMENT_TARGET:-}" \
            bash /guix/build.sh
