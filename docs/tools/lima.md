# Lima

## 概要

macOS 上で軽量に Linux 仮想マシンを起動・管理できる CLI ツール。
Docker Desktop の VM 部分相当を独立して使えるイメージ。Apple Silicon ネイティブ対応。

## このプロジェクトでの役割

自作OSのビルドには Linux ツールチェイン (clang/lld + UEFI 周辺) が必要。
Apple Silicon Mac 上に Ubuntu 20.04 (ARM64) を立て、その中でビルド・実行する基盤として使う。

## インストール

```bash
brew install lima
```

## 主要コマンド

| コマンド | 用途 |
|---|---|
| `limactl start <yaml>` | YAML 定義から VM を作成・起動 |
| `limactl start <name>` | 既存 VM を再開 |
| `limactl stop <name>` | VM 停止 |
| `limactl shell <name>` | VM 内 shell に入る (sshラッパ) |
| `limactl shell <name> -- <cmd>` | VM 内でコマンドを1回実行 |
| `limactl list` | VM 一覧表示 |
| `limactl delete <name>` | VM 完全削除 |

## 設定ファイル

このプロジェクトでは `../mikanos.yaml` を使用。主な設定項目:

| 項目 | 説明 |
|---|---|
| `images` | ベース OS の cloud image URL |
| `cpus` / `memory` / `disk` | リソース割当 |
| `mounts` | macOS 側ディレクトリの VM 内マウント |
| `provision` | 初回起動時に走るスクリプト |

config ファイル本体は `~/.lima/<name>/lima.yaml` に複製される。マウントパス変更時はそちらも編集要。

## 特性

- **virtiofs マウント**: macOS のディレクトリを VM 内に低オーバーヘッドで共有。書き込みも双方向
- **ポート自動フォワード**: VM 内で listen したポート (例: 5901) は自動で macOS 側 127.0.0.1 から見える
- **Apple Silicon 対応**: vz ハイパーバイザーで ARM64 VM をネイティブ速度で起動

## 参考

- 公式: <https://lima-vm.io/>
- GitHub: <https://github.com/lima-vm/lima>
