# 手順 06: C ビルド版 BOOTX64.EFI を QEMU で再実行 (mikanos book day02a 前半)

手順 05 で C ソース (`hello.c`) から `BOOTX64.EFI` をビルドし直した後、
QEMU で新版を起動して動作確認する。

okteta 版の初回実行 (手順 04) と違って、**前回起動した QEMU をいったん停止し、
ブート配置を更新してから再起動する**手順が必要になる。

## 前提

- 手順 04 を一度実施済 (`efi-disk/EFI/BOOT/BOOTX64.EFI` が存在する)
- 手順 05 完了 (osdev 直下の `BOOTX64.EFI` が新版に更新済)
- VM 内に QEMU + OVMF + TigerVNC Viewer (macOS 側) 導入済

## 手順

### 1. 旧 QEMU プロセスを停止

```bash
limactl shell mikanos -- sudo pkill -9 -x qemu-system-x86
sleep 1
```

確認:

```bash
limactl shell mikanos -- pgrep -ax qemu-system-x86
# (何も出なければ停止完了)
```

> `-x` はプロセス名 (comm。15 文字に切り詰められるため `qemu-system-x86`) への完全一致。
> `-f qemu-system-x86_64` のようにコマンドライン全体へのマッチを使うと、`bash -c` でまとめて実行した際に
> **その文字列を含む自分自身のシェルにもマッチして途中で死ぬ**ため使わないこと (実機で確認済みの罠)。

### 2. 新 BOOTX64.EFI をブート位置に上書き

```bash
limactl shell mikanos -- bash -c '
cd /Users/kentafujimori/workspace/local/osdev
cp BOOTX64.EFI efi-disk/EFI/BOOT/BOOTX64.EFI
ls -la efi-disk/EFI/BOOT/BOOTX64.EFI
'
```

サイズと時刻が新ビルドのものに変わっていれば OK。

### 3. OVMF_VARS を再コピー (毎回クリーンに)

```bash
limactl shell mikanos -- cp /usr/share/OVMF/OVMF_VARS.fd /tmp/OVMF_VARS.fd
```

### 4. QEMU 起動

```bash
limactl shell mikanos -- bash -c '
qemu-system-x86_64 \
  -m 256M \
  -drive if=pflash,format=raw,readonly=on,file=/usr/share/OVMF/OVMF_CODE.fd \
  -drive if=pflash,format=raw,file=/tmp/OVMF_VARS.fd \
  -drive format=raw,file=fat:rw:/Users/kentafujimori/workspace/local/osdev/efi-disk \
  -vnc :2 \
  -daemonize
'
```

### 5. Lima ポートフォワード安定待ち

```bash
sleep 3
nc -zv 127.0.0.1 5902
# "succeeded" になればOK
```

> QEMU は起動直後でも、Lima がポートフォワードを反映するのに 1〜3 秒かかる。
> 待たずに viewer を立ち上げると Connection refused になることがある。

### 6. TigerVNC Viewer で接続

```bash
/Applications/TigerVNC.app/Contents/MacOS/vncviewer 127.0.0.1:5902 &
```

## 期待される画面

```
BdsDxe: failed to load Boot0001 "...DVD-ROM..." Not Found
BdsDxe: loading  Boot0002 "...HARDDISK..."
BdsDxe: starting Boot0002 "...HARDDISK..."
Hello, World!
```

> okteta 手書き版 (手順 04) では `Hello, world!` (小文字 w) だったが、
> C ソース版は `L"Hello, World!\r\n"` なので **W が大文字** になる。
> これが「同じ場所から起動しているが新しいバイナリ」である視覚的な証拠。

## ワンライナー (慣れたら)

毎回手順 1〜6 を打つのは面倒なので、まとめて実行する shell ワンライナー:

```bash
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
  -vnc :2 -daemonize
'
sleep 3
/Applications/TigerVNC.app/Contents/MacOS/vncviewer 127.0.0.1:5902 &
```

`~/bin/run-bootx64.sh` などに保存しておくと、`hello.c` 編集 → 手順 05 でビルド → このスクリプト一発、というイテレーションが回せる。

## イテレーションサイクルの全体像

```
[macOS で hello.c 編集]
        ↓
[VM内: clang+lld でビルド (手順05)]       ← BOOTX64.EFI 更新
        ↓
[VM内: 旧QEMU停止 + efi-disk更新 + 新QEMU起動]   ← 本手順
        ↓
[macOS で TigerVNC Viewer 接続]
        ↓
[期待動作確認] → 違いがあれば hello.c に戻る
```

## トラブルシューティング

| 症状 | 対処 |
|---|---|
| `Address already in use` で QEMU 起動失敗 | 旧 QEMU が残っている。`sudo pkill -9 -x qemu-system-x86` で確実に止める |
| 新版を起動したつもりが古い画面 (`world` 小文字) のまま | `cp BOOTX64.EFI efi-disk/EFI/BOOT/` を忘れている |
| `cp: cannot stat 'BOOTX64.EFI'` | osdev 直下に居ないか、手順 05 でビルドできていない |
| TigerVNC が `Connection refused` | Lima ポートフォワードがまだ反映されてない。`sleep 3` 後にリトライ |
| 画面に何も変化が無い | OVMF_VARS が古いまま。`/tmp/OVMF_VARS.fd` を再コピー |

## 関連手順

- ビルド: [05-c-build.md](./05-c-build.md)
- 初回起動 (okteta 版): [04-run-bootx64.md](./04-run-bootx64.md)
