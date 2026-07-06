# 手順 04: BOOTX64.EFI を QEMU で実行 (mikanos book day01)

ビルドした `BOOTX64.EFI` を QEMU + OVMF で起動し、画面に `Hello, world!` が出るか確認する。

ディレクトリを直接 FAT 扱いさせる方式 (`fat:rw`) を採用。ディスクイメージ作成不要で、`cp` 一回で更新できる。

## 前提

- 手順 03 完了 (`BOOTX64.EFI` が osdev 直下にある)
- VM 内に OVMF + qemu-system-x86 導入済 (未導入なら下記)

```bash
limactl shell mikanos
sudo apt install -y ovmf qemu-system-x86
```

- macOS 側に TigerVNC Viewer 導入済 (未導入なら `brew install --cask tigervnc-viewer`)

## 手順

### 1. ブート用ディレクトリ作成

VM 内で:

```bash
cd /Users/kentafujimori/workspace/local/osdev
mkdir -p efi-disk/EFI/BOOT
cp BOOTX64.EFI efi-disk/EFI/BOOT/
```

UEFI は `/EFI/BOOT/BOOTX64.EFI` を自動的に拾うため、この構造で配置する。

### 2. OVMF_VARS をローカルコピー

```bash
cp /usr/share/OVMF/OVMF_VARS.fd /tmp/OVMF_VARS.fd
```

> `OVMF_VARS.fd` は QEMU が起動中に書き換える領域。
> 共有マウントの上だと virtiofs のキャッシュ不整合が起きうるので、`/tmp/` (ゲスト ext4) に置く。

### 3. QEMU 起動

```bash
qemu-system-x86_64 \
  -m 256M \
  -drive if=pflash,format=raw,readonly=on,file=/usr/share/OVMF/OVMF_CODE.fd \
  -drive if=pflash,format=raw,file=/tmp/OVMF_VARS.fd \
  -drive format=raw,file=fat:rw:/Users/kentafujimori/workspace/local/osdev/efi-disk \
  -vnc :2 \
  -daemonize
```

主要オプション:

| オプション | 役割 |
|---|---|
| `-m 256M` | ゲストメモリ 256MB |
| `-drive if=pflash,...,file=OVMF_CODE.fd` | UEFI ファームウェア (読込専用) |
| `-drive if=pflash,...,file=OVMF_VARS.fd` | UEFI 変数領域 (書込可) |
| `-drive format=raw,file=fat:rw:<dir>` | ディレクトリを FAT として QEMU に見せる |
| `-vnc :2` | VNC ディスプレイ番号 :2 (ポート 5902)。XFCE が :1 を使うため重複回避 |
| `-daemonize` | バックグラウンド常駐。ターミナルを閉じても落ちない |

### 4. macOS から画面を見る

別の macOS ターミナルで:

```bash
/Applications/TigerVNC.app/Contents/MacOS/vncviewer 127.0.0.1:5902 &
```

> macOS 標準の Screen Sharing.app は QEMU 内蔵 VNC との相性が悪く接続中ハングするため、TigerVNC Viewer 必須。詳細: [../tools/tigervnc.md](../tools/tigervnc.md)

### 5. 起動シーケンス (期待動作)

TigerVNC ウィンドウに以下が順に表示される:

```
BdsDxe: failed to load Boot0001 "UEFI QEMU DVD-ROM ..." Not Found
   ↑ DVD ドライブが無いので失敗。正常な動作
BdsDxe: loading  Boot0002 "UEFI QEMU HARDDISK QM00001"
BdsDxe: starting Boot0002 "UEFI QEMU HARDDISK QM00001"
Hello, world!
   ↑ efi_main の OutputString が成功 ✅
```

その後 CPU は `hlt` で停止 (使用率 0%)、カーソル/入力は受け付けない (まだ入力ハンドラを書いていないため、これで正常)。

## 終了

```bash
limactl shell mikanos -- sudo pkill -9 -x qemu-system-x86
```

TigerVNC ウィンドウを閉じても QEMU は動き続ける (`-daemonize` のため)。完全停止には上記コマンド必須。

## トラブルシューティング

| 症状 | 原因と対処 |
|---|---|
| `Could not open '/usr/share/OVMF/OVMF_CODE.fd'` | macOS 側で実行している。`limactl shell mikanos` で VM に入ってから |
| UEFI Shell に落ちる | BOOTX64.EFI 配置位置ミス。`fs0:` → `ls EFI\BOOT` で配置確認 |
| 画面真っ黒のまま | OVMF が起動してない。`OVMF_CODE.fd` のパス確認 |
| `Hello, world!` 出ずすぐ落ちる | `BOOTX64.EFI` の中身に問題。再ビルド or 再記述 |
| Screen Sharing が「接続中」のまま進まない | QEMU 内蔵 VNC は macOS 標準 Screen Sharing と相性悪。TigerVNC Viewer を使うこと |
| TigerVNC でカーソル/キーが効かない | OS が `hlt` 無限ループ。入力ハンドラを実装するまで反応しない (正常) |
| `Address already in use` で QEMU 起動失敗 | 古い QEMU プロセスが残存。`sudo pkill -9 -x qemu-system-x86` で停止後リトライ |

## 次の手順

C ソースを書き換えてビルドし直したら → [05-c-build.md](./05-c-build.md) でビルド → [06-c-run-bootx64.md](./06-c-run-bootx64.md) で再実行
