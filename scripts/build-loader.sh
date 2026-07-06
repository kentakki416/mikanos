#!/bin/bash
# mikanos のブートローダをビルドして起動ディスクに配置する。
#
# やること (すべて VM 内で実行される):
#   1. mikanos/MikanLoaderPkg を ~/edk2/ に実コピー (symlink は使わない方針のため、
#      編集が反映されないコピーの弱点をビルドごとの再コピーで塞ぐ)
#   2. EDK II でビルド
#   3. 成果物 Loader.efi を efi-disk/EFI/BOOT/BOOTX64.EFI に配置
#
# 使い方: macOS のターミナルから  bash scripts/build-loader.sh
set -e
OSDEV=/Users/kentafujimori/workspace/local/osdev

limactl shell mikanos -- bash -c '
set -e
OSDEV=/Users/kentafujimori/workspace/local/osdev

rm -rf ~/edk2/MikanLoaderPkg
cp -r "$OSDEV/mikanos/MikanLoaderPkg" ~/edk2/MikanLoaderPkg

cd ~/edk2
source edksetup.sh >/dev/null
source ~/osbook/devenv/buildenv.sh
build

cp ~/edk2/Build/MikanLoaderX64/DEBUG_CLANGDWARF/X64/Loader.efi \
   "$OSDEV/efi-disk/EFI/BOOT/BOOTX64.EFI"
echo "OK: Loader.efi を efi-disk/EFI/BOOT/BOOTX64.EFI に配置した"
'
