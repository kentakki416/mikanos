# QEMU

## 概要

オープンソースの汎用 CPU エミュレーター / 仮想化ソフト。
x86_64・ARM64・RISC-V など多数のアーキテクチャをエミュレートできる。

## このプロジェクトでの役割

2つの用途で使用:

1. **macOS 側**: Lima が内部で QEMU を呼び出して Ubuntu VM を起動 (ARM64 ネイティブ)
2. **VM 内**: 自作 OS (x86_64) を実機なしに起動・デバッグ

VM 内の QEMU は Apple Silicon 上で x86_64 をエミュレートするため、本来より遅いが学習用途には十分。

## インストール

```bash
# macOS
brew install qemu

# Ubuntu VM 内
sudo apt install qemu-system-x86
```

## 主要コマンド

### qemu-system-x86_64

x86_64 PC をエミュレートして起動するメインコマンド。

| オプション | 用途 |
|---|---|
| `-m 256M` | ゲストに割り当てるメモリ |
| `-drive if=pflash,...,file=OVMF_CODE.fd` | UEFI ファームウェア (読込専用) |
| `-drive if=pflash,...,file=OVMF_VARS.fd` | UEFI 変数領域 (書込可) |
| `-drive format=raw,file=fat:rw:<dir>` | ディレクトリを FAT として疑似的に見せる |
| `-hda disk.img` | 通常のディスクイメージ |
| `-vnc :N` | VNC サーバー起動 (ポート `5900+N`) |
| `-nographic` | GUI 出力なし (シリアルのみ) |
| `-monitor stdio` | QEMU モニタを stdin/stdout に |

### qemu-img

ディスクイメージ作成ユーティリティ。

```bash
qemu-img create -f raw disk.img 200M    # 200MB の生イメージを作る
qemu-img info disk.img                  # イメージ情報
qemu-img convert -O qcow2 a.img b.qcow2 # 形式変換
```

`dd if=/dev/zero of=disk.img bs=1M count=200` と同等だが、QEMU 標準ツールなので推奨。

## OS開発で使う典型パターン

```bash
qemu-system-x86_64 \
  -m 256M \
  -drive if=pflash,format=raw,readonly=on,file=/usr/share/OVMF/OVMF_CODE.fd \
  -drive if=pflash,format=raw,file=/tmp/OVMF_VARS.fd \
  -hda disk.img \
  -vnc :2
```

## 参考

- 公式: <https://www.qemu.org/>
- マニュアル: <https://www.qemu.org/docs/master/system/qemu-manpage.html>
