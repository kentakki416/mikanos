# OVMF (Open Virtual Machine Firmware)

## 概要

QEMU 用のオープンソース UEFI ファームウェア。
実機の **マザーボード上の UEFI BIOS と同等の機能** をソフトウェアとして提供する。
EDK II プロジェクトの一部としてビルド・配布されている。

## このプロジェクトでの役割

QEMU でブートさせる際の「ファームウェア」役。
これがないと QEMU はデフォルトの SeaBIOS (レガシー BIOS) で起動してしまい、UEFI アプリ (`BOOTX64.EFI`) を読み込めない。

## インストール

```bash
# Ubuntu VM 内
sudo apt install ovmf
```

インストール後、`/usr/share/OVMF/` に複数のファームウェアファイルが配置される。

## ファイル一覧

| ファイル | 用途 |
|---|---|
| **OVMF_CODE.fd** | UEFI コード本体 (読込専用で使う) |
| **OVMF_VARS.fd** | UEFI 変数領域 (NVRAM 相当、書込可) |
| OVMF_CODE_4M.fd | 4MB 版 (Secure Boot 対応用に大きめ) |
| OVMF_CODE.secboot.fd | Secure Boot 有効版 |
| OVMF_VARS.snakeoil.fd | テスト用署名鍵入り変数 |

通常は **`OVMF_CODE.fd` + `OVMF_VARS.fd`** の組み合わせを使う。

## QEMU での使い方

```bash
# OVMF_VARS は書き込み発生するため、毎回 /tmp などにコピーして使う
cp /usr/share/OVMF/OVMF_VARS.fd /tmp/OVMF_VARS.fd

qemu-system-x86_64 \
  -drive if=pflash,format=raw,readonly=on,file=/usr/share/OVMF/OVMF_CODE.fd \
  -drive if=pflash,format=raw,file=/tmp/OVMF_VARS.fd \
  ...
```

- `if=pflash` で「フラッシュメモリ」として接続
- `OVMF_CODE.fd` は `readonly=on` で安全に
- `OVMF_VARS.fd` は毎回コピーすることでクリーン状態を保つ

## UEFI ブート順序

OVMF は ESP (EFI System Partition) を探し、以下の順で起動を試みる:

1. NVRAM に登録されたブートエントリ
2. **`/EFI/BOOT/BOOTX64.EFI`** (リムーバブルメディアのデフォルト)

自作 OS では 2 のパスに `BOOTX64.EFI` を置けば自動起動する。

## 参考

- EDK II: <https://github.com/tianocore/edk2>
- OVMF 解説 (Ubuntu): <https://wiki.ubuntu.com/UEFI/OVMF>
