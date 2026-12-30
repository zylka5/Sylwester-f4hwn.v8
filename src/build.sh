#!/usr/bin/env bash
# Sylwester v2.4 paged: root + 7 leaves (menu/count/fire/toast/edit/sync/sync2), author zylka
set -euo pipefail
cd "$(dirname "$0")"
TC="$HOME/workspace/tools/arm-gnu-toolchain-13.3.rel1-x86_64-arm-none-eabi/bin"
export PATH="$TC:$PATH"
CFLAGS="-mcpu=cortex-m0plus -mthumb -Oz -fno-jump-tables -std=gnu11 \
  -ffreestanding -fno-builtin -fno-common -fomit-frame-pointer \
  -ffunction-sections -fdata-sections -Wall -Wextra"
# shellcheck disable=SC2086
arm-none-eabi-gcc $CFLAGS -nostdlib -nostartfiles -T root.ld \
  -Wl,--gc-sections -Wl,-Map=root.map -Wl,--build-id=none \
  -Wl,--no-warn-rwx-segments root.c -lgcc -o root.elf
arm-none-eabi-objcopy -O binary root.elf root.bin
for leaf in menu count fire toast edit sync sync2; do
  # shellcheck disable=SC2086
  arm-none-eabi-gcc $CFLAGS -nostdlib -nostartfiles -T leaf.ld \
    -Wl,--gc-sections -Wl,-Map=leaf_$leaf.map -Wl,--build-id=none \
    -Wl,--no-warn-rwx-segments -Wl,--just-symbols=root.elf \
    leaf_$leaf.c -lgcc -o leaf_$leaf.elf
  arm-none-eabi-objcopy -O binary leaf_$leaf.elf leaf_$leaf.bin
done
python3 pack_app.py root.bin ../sylwester.app --name Sylwester --ver 2.4 \
  --api-min 5 --vma 0x20000280 --screensaver --require serial \
  --win-size 0x980 \
  --leaf leaf_menu.bin --leaf leaf_count.bin \
  --leaf leaf_fire.bin --leaf leaf_toast.bin \
  --leaf leaf_edit.bin --leaf leaf_sync.bin --leaf leaf_sync2.bin
arm-none-eabi-size root.elf leaf_menu.elf leaf_count.elf \
  leaf_fire.elf leaf_toast.elf leaf_edit.elf leaf_sync.elf leaf_sync2.elf
ls -l ../sylwester.app root.bin leaf_*.bin
sha256sum ../sylwester.app
