# 手順 01: Lima VM セットアップ

Apple Silicon Mac 上に Ubuntu 20.04 (ARM64) を Lima で立てる。
ここで構築した VM がこの後のすべての作業 (UEFI ビルド、QEMU 実行) のベースになる。

## 前提

- macOS (Apple Silicon)
- Homebrew インストール済

## 1. Lima と QEMU をインストール

```bash
brew install lima qemu
```

## 2. Lima 設定ファイル確認

プロジェクト直下の [`mikanos.yaml`](../../mikanos.yaml) を使う。主な設定:

| 設定 | 値 | 意味 |
|---|---|---|
| イメージ | Ubuntu 20.04 cloud image (ARM64) | mikanos-build がサポートする Ubuntu 版 |
| リソース | 4 CPU / 6GiB メモリ / 30GiB ディスク | EDK II ビルド + QEMU 実行に十分な量 |
| mounts | このリポジトリを writable でマウント | macOS と VM で同じパスを共有 (virtiofs) |
| provision | build-essential, git, ansible, qemu-system-x86 等を初回導入 | 手順 05〜07 で使う基本ツール |

> yaml 内の `ssh.forwardX11` 設定は、初期に試した X11 転送 (XQuartz) 方式の名残で、**最終的な手順では使わない** (画面は手順 02 の VNC で見る)。残っていても害はない。

## 3. VM 起動

```bash
cd /Users/kentafujimori/workspace/local/osdev
limactl start --name=mikanos --tty=false ./mikanos.yaml
```

初回は Ubuntu イメージ (約 600MB) ダウンロード + プロビジョニングで 5-10 分。

## 4. 起動確認

```bash
limactl list
# NAME       STATUS     SSH                CPUS    MEMORY    DISK     DIR
# mikanos    Running    127.0.0.1:xxxxx    4       6GiB      30GiB    ~/.lima/mikanos
```

## 5. VM 内ログイン確認

```bash
limactl shell mikanos -- bash -c 'lsb_release -a; uname -m; ls /Users/kentafujimori/workspace/local/osdev/'
```

期待する出力:
- Ubuntu 20.04.6 LTS / aarch64
- 共有マウント先に macOS 側ファイル一覧が表示される

## VM 操作チートシート

```bash
limactl shell mikanos          # VM に入る
limactl shell mikanos -- <cmd> # VM 内でコマンド実行
limactl stop  mikanos          # 停止
limactl start mikanos          # 再開
limactl list                   # 状態確認
limactl delete mikanos         # 完全削除 (やり直し時)
```

## 次の手順

- [02-gui-setup.md](./02-gui-setup.md) (GUI 環境)
- [03-uefi-hello.md](./03-uefi-hello.md) (UEFI Hello World 手書き)
