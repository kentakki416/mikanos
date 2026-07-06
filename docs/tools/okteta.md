# Okteta

## 概要

KDE プロジェクト製のオープンソースバイナリエディタ。
バイト単位での編集・検索・差分比較ができ、ファイル構造解析にも対応。

## このプロジェクトでの役割

`BOOTX64.EFI` 等のバイナリファイルの中身を確認・編集する。
PE ヘッダのオフセット、UEFI Subsystem 値、エントリポイントアドレスなどを直接見られる。

## インストール

```bash
# Ubuntu VM 内
sudo apt install okteta
```

KDE 系なので Qt + KF5 ライブラリ群がまとめて入る (約 200MB)。

## 起動

VNC で接続した XFCE デスクトップのターミナルから:

```bash
okteta &                       # 空で起動
okteta BOOTX64.EFI &           # ファイル指定で起動
```

`&` 付きで実行するとターミナルを占有しない。

## 主な機能

| 機能 | ショートカット / メニュー |
|---|---|
| 16進/10進/2進 表示切替 | View → Values Column |
| 文字列検索 | Ctrl+F |
| バイトパターン検索 | Edit → Find Bytes |
| バイト挿入 / 上書き切替 | Insert キー |
| 構造解析 (Structures tool) | Tools → Structures |
| 差分比較 | Tools → Compare Bytes |

## ファイル書き込みできない場合

`File → Save` で **permission denied** になるのは権限不足のサイン:

- 書き込み可能な場所 (`~/`, `/tmp/`, 共有マウント) で開いていれば問題なし
- システムファイル (`/etc/`, `/usr/`) を編集する場合は root 起動が必要:

```bash
xhost +local:
sudo -E okteta /path/to/file
xhost -local:
```

詳細は `../setup/02-gui-setup.md` のトラブルシューティング参照。

## 参考

- 公式: <https://apps.kde.org/okteta/>
- KDE Project: <https://invent.kde.org/utilities/okteta>
