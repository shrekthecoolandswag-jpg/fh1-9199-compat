#!/usr/bin/env bash
# Build the OpenXeChain Xbox 360 toolchain for this repository's standalone probe.
# This script intentionally lives in the FH1 compatibility repository; it does
# not clone or depend on the wireless-adapter repository.
set -euo pipefail

ROOT="${OXC_ROOT:-/opt/openxechain}"
SRC="${ROOT}/src"
PREFIX="${PREFIX:-${ROOT}/sysroot}"
PARALLEL="${PARALLEL:-4}"
LOG_KEEP="${ROOT}/build.log"

if [[ ! -f "${SRC}/build-toolchain.sh" ]]; then
    echo "Missing OpenXeChain buildscript at ${SRC}/build-toolchain.sh" >&2
    exit 1
fi

cd "${SRC}"

# CI-specific adjustments to the upstream OpenXeChain build:
# - keep LLVM's link peak memory bounded;
# - use lld for host-side LLVM links;
# - use clang -E with the xecore temporary include path for Newlib;
# - avoid DWARF emission in the target Newlib build;
# - preserve the upstream build log for CI diagnostics.
sed \
    -e 's|-DLLVM_INSTALL_TOOLCHAIN_ONLY=true \\|-DLLVM_INSTALL_TOOLCHAIN_ONLY=true -DLLVM_PARALLEL_LINK_JOBS=1 -DLLVM_USE_LINKER=lld \\|' \
    -e 's|^rm -f build.log$|cp build.log "'"${LOG_KEEP}"'"|' \
    -e 's|CPP="${PREFIX}/bin/clang-cpp"|CPP="${PREFIX}/bin/clang -E -nostdlib -I${PWD}/xecorelibtmp/include"|' \
    -e 's|^    --enable-newlib-iconv >>|    CFLAGS="-O2" --enable-newlib-iconv >>|' \
    build-toolchain.sh > build-fh1-ci.sh

grep -q LLVM_PARALLEL_LINK_JOBS build-fh1-ci.sh
grep -q 'clang -E -nostdlib' build-fh1-ci.sh
grep -q 'CFLAGS="-O2" --enable-newlib-iconv' build-fh1-ci.sh

mkdir -p "${PREFIX}"
env -u C_INCLUDE_PATH -u CPLUS_INCLUDE_PATH -u LIBRARY_PATH \
    PREFIX="${PREFIX}" PARALLEL="${PARALLEL}" \
    bash build-fh1-ci.sh
