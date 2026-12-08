#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-only
# Build Image and DTBs for gauguin.
# Usage: ./build-gauguin.sh [out-dir]
set -e
SRC=$(cd "$(dirname "$0")" && pwd)
OUT=${1:-$SRC/../../../out-kernel/gauguin-tundra-6.18}
PREBUILTS=${PREBUILTS:-$HOME/pos-17q2/prebuilts}
CLANG=${CLANG:-$PREBUILTS/clang/host/linux-x86/clang-r596125/bin}
export KBUILD_BUILD_HOST=${KBUILD_BUILD_HOST:-localhost}
export PATH=$CLANG:$PREBUILTS/kernel-build-tools/linux-x86/bin:$PATH
M="make -C $SRC O=$OUT ARCH=arm64 LLVM=1 LLVM_IAS=1"
mkdir -p "$OUT"
$M gki_defconfig
$SRC/scripts/kconfig/merge_config.sh -m -O "$OUT" "$OUT/.config" \
	"$SRC/arch/arm64/configs/vendor/gauguin.config" >/dev/null
$M olddefconfig
nice $M -j${JOBS:-32} Image Image.gz dtbs
