# Clang / LLD (UEFIアプリビルド用)

## 概要

LLVM プロジェクトの C/C++ コンパイラ (`clang`) とリンカ (`lld`)。
GCC と互換だが、**ターゲットを `x86_64-unknown-windows` に切り替えるだけで UEFI 実行ファイル (PE/COFF)** が出せるのが最大の特徴。

## このプロジェクトでの役割

`hello.c` のような C ソースを `BOOTX64.EFI` (UEFI アプリ) にコンパイルするのに使う。
GCC では別途 cross-compiler (`x86_64-elf-gcc`) のビルドが必要だが、Clang ならビルド済みのものを `apt install` するだけで済む。

## インストール

```bash
# Ubuntu VM 内
sudo apt install clang lld
```

## UEFI アプリビルドの定型コマンド

```bash
clang -target x86_64-unknown-windows \
      -ffreestanding -fshort-wchar -mno-red-zone -nostdlib \
      -Wl,-entry:efi_main \
      -Wl,-subsystem:efi_application \
      -fuse-ld=lld-link \
      hello.c -o BOOTX64.EFI
```

### 各オプションの意味

| オプション | 意味 |
|---|---|
| `-target x86_64-unknown-windows` | 出力形式を PE/COFF (UEFI 用) に切り替え |
| `-ffreestanding` | 標準ライブラリ依存をオフ (OS なし環境向け) |
| `-fshort-wchar` | `wchar_t` を 16bit に。`L"..."` を UTF-16 にするのに必要 |
| `-mno-red-zone` | UEFI 仕様で red zone 使用禁止 (割り込み破壊回避) |
| `-nostdlib` | libc 等をリンクしない |
| `-Wl,-entry:efi_main` | エントリポイントを `efi_main` に |
| `-Wl,-subsystem:efi_application` | PE ヘッダの Subsystem を EFI Application (10) に |
| `-fuse-ld=lld-link` | リンカに lld の Windows モード (`lld-link`) を使う |

## PE/COFF 出力確認

```bash
file BOOTX64.EFI
# → PE32+ executable (EFI application) x86-64
```

## 参考

- Clang: <https://clang.llvm.org/>
- LLD: <https://lld.llvm.org/>
- UEFI 出力解説: <https://wiki.osdev.org/UEFI>
