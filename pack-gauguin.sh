#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-only
# Pack a header v2 boot.img for a test boot.
# Usage: RAMDISK=<cpio> ./pack-gauguin.sh <out.img> [extra cmdline...]
set -euo pipefail
SRC=$(cd "$(dirname "$0")" && pwd)
OUT=${OUT:-$SRC/../../../out-kernel/gauguin-tundra-6.18}
MKBOOTIMG=${MKBOOTIMG:-$HOME/pos-17q2/system/tools/mkbootimg/mkbootimg.py}
IMG=$1; shift
: "${RAMDISK:?set RAMDISK to the ramdisk cpio}"
BASE="androidboot.hardware=qcom androidboot.memcg=1 lpm_levels.sleep_disabled=1 msm_rtb.filter=0x237 service_locator.enable=1 androidboot.usbcontroller=a600000.dwc3 swiotlb=2048 cgroup.memory=nokmem,nosocket loop.max_part=7"
"$MKBOOTIMG" --header_version 2 --os_version 17.0.0 --os_patch_level ${OS_PATCH_LEVEL:-2026-12} \
	--kernel "$OUT/arch/arm64/boot/${KERNEL:-Image.gz}" --ramdisk "$RAMDISK" \
	--dtb "$OUT/arch/arm64/boot/dts/vendor/qcom/gauguin.dtb" \
	--pagesize 0x1000 --base 0x0 --kernel_offset 0x8000 --ramdisk_offset 0x01000000 \
	--second_offset 0x0 --tags_offset 0x100 --dtb_offset 0x01f00000 \
	--cmdline "$BASE $*" --output "$IMG"
echo "wrote $IMG"
