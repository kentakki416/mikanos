# FAT 関連ツール (dosfstools + mtools)

## 概要

FAT12/16/32 ファイルシステムを Linux 上で扱うためのツール群。

- **dosfstools**: `mkfs.vfat` などフォーマット系コマンド
- **mtools**: `mcopy`, `mmd` などマウント不要でファイル操作

## このプロジェクトでの役割

UEFI ブートには **FAT32 でフォーマットされた ESP (EFI System Partition)** が必要。
ディスクイメージを作って `/EFI/BOOT/BOOTX64.EFI` を配置するのに使う。

`mount -o loop` でも同じことはできるが、それには sudo が必要。mtools はユーザ権限のまま FAT 内を読み書きできる利点がある。

## インストール

```bash
# Ubuntu VM 内
sudo apt install dosfstools mtools
```

## 主要コマンド

### dosfstools

| コマンド | 用途 |
|---|---|
| `mkfs.vfat -F 32 disk.img` | FAT32 フォーマット |
| `mkfs.fat -n 'BOOT' -s 2 -f 2 -R 32 -F 32 disk.img` | ラベル + 詳細設定付きで FAT32 化 (mikanos本流儀) |

主要オプション:
- `-F 32`: FAT32 指定 (12/16/32)
- `-n 'NAME'`: ボリュームラベル
- `-s 2`: クラスタあたりセクタ数
- `-f 2`: FAT 個数
- `-R 32`: 予約セクタ数

### mtools

ドライブを `::` で表す独自記法を使う (`A:` の代わりに `::`)。

| コマンド | 用途 |
|---|---|
| `mmd -i disk.img ::/EFI` | ディスク内にディレクトリ作成 |
| `mcopy -i disk.img file ::/path/` | ファイルをディスク内にコピー |
| `mdir -i disk.img ::/` | ディスク内一覧 |
| `mtype -i disk.img ::/file.txt` | ファイル内容表示 |
| `mdel -i disk.img ::/file` | ファイル削除 |

## ESP 作成の典型パターン

```bash
qemu-img create -f raw disk.img 64M
mkfs.vfat -F 32 disk.img
mmd -i disk.img ::/EFI ::/EFI/BOOT
mcopy -i disk.img BOOTX64.EFI ::/EFI/BOOT/BOOTX64.EFI
```

## mount 方式との比較

```bash
# mount 方式 (sudo必要、ループバックデバイス使用)
sudo mount -o loop disk.img mnt/
sudo cp BOOTX64.EFI mnt/EFI/BOOT/
sudo umount mnt/

# mtools 方式 (sudoなし、ループ不使用)
mcopy -i disk.img BOOTX64.EFI ::/EFI/BOOT/
```

VM 内・コンテナ内でも安定して動くので mtools 推奨。

## 参考

- dosfstools: <https://github.com/dosfstools/dosfstools>
- mtools: <https://www.gnu.org/software/mtools/>
