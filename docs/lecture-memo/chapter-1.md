## メモ

* ２進数は0bのプレフィックス
* 16進数は0xのプレフィックス
* 文字を２進数で表現できるように対応付けたものを**文字コード**と言う。ex.) ASCIIコード, Shift-JIS. ASCIIコードは1文字が1バイト

<実行可能ファイルの実行フロー>ffl
1. コンピュータの電源が起動
2. CPUがBIOSを起動
3. BIOSがコンピュータの初期化後に、接続されているストレージから実行可能ファイルを探してメインメモリに保存
4. CPUが実行可能ファイル（BOOTX64.EFI）を実行

## 実行したコマンド

```bash
# ① hello.c をコンパイル&リンク (BOOTX64.EFI 生成)
limactl shell mikanos -- bash -c '
cd /Users/kentafujimori/workspace/local/osdev
clang -target x86_64-unknown-windows \
      -ffreestanding -fshort-wchar -mno-red-zone -nostdlib \
      -Wl,-entry:efi_main \
      -Wl,-subsystem:efi_application \
      -fuse-ld=lld-link \
      hello.c -o BOOTX64.EFI
file BOOTX64.EFI'

# ② 起動ディスクに配置して QEMU 起動
limactl shell mikanos -- bash -c '
sudo pkill -9 -x qemu-system-x86 || true
sleep 1
cd /Users/kentafujimori/workspace/local/osdev
cp BOOTX64.EFI efi-disk/EFI/BOOT/BOOTX64.EFI
cp /usr/share/OVMF/OVMF_VARS.fd /tmp/OVMF_VARS.fd
qemu-system-x86_64 -m 256M \
  -drive if=pflash,format=raw,readonly=on,file=/usr/share/OVMF/OVMF_CODE.fd \
  -drive if=pflash,format=raw,file=/tmp/OVMF_VARS.fd \
  -drive format=raw,file=fat:rw:/Users/kentafujimori/workspace/local/osdev/efi-disk \
  -vnc :2 -daemonize'

# ③ 画面確認 (Hello, World! が表示される)
/Applications/TigerVNC.app/Contents/MacOS/vncviewer 127.0.0.1:5902 &
```