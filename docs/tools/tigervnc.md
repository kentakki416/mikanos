# TigerVNC

## 概要

オープンソースの高性能 VNC (Virtual Network Computing) 実装。
リモートのデスクトップ画面を別マシンから操作できるようにする。
**サーバー** と **ビューア (Viewer)** が独立して提供されている。

## このプロジェクトでの役割

このプロジェクトでは2つの形態でTigerVNCを使う:

| 形態 | 動く場所 | 用途 | 接続先 |
|---|---|---|---|
| **TigerVNC サーバー** (Xvnc) | Lima VM (Ubuntu) | XFCE デスクトップを仮想ディスプレイで動かす | macOS から `vnc://127.0.0.1:5901` |
| **TigerVNC Viewer** | macOS | QEMU 内蔵 VNC サーバーに接続するクライアント | `127.0.0.1:5902` (QEMU) |

なぜ Viewer も TigerVNC かというと: macOS 標準の Screen Sharing.app は QEMU 内蔵 VNC サーバーとプロトコル相性が悪く、接続時にハングする。
TigerVNC Viewer は素の RFB プロトコルを正しく扱うため、QEMU とも安定して繋がる (詳細は本ページ末尾の「補足: macOS Screen Sharing との違い」を参照)。

## インストール

### サーバー (Ubuntu VM 内)

```bash
sudo apt install tigervnc-standalone-server
```

`tigervnc-standalone-server` はディスプレイマネージャ非依存で動く版。

### Viewer (macOS 側)

```bash
brew install --cask tigervnc-viewer
```

`/Applications/TigerVNC.app` がインストールされる。
中の実体は `/Applications/TigerVNC.app/Contents/MacOS/vncviewer` バイナリ。

## 主要コマンド

### サーバー側 (Ubuntu VM 内)

| コマンド | 用途 |
|---|---|
| `vncserver :N -geometry WxH -localhost no` | 仮想ディスプレイ `:N` でサーバー起動 (ポート `5900+N`) |
| `vncserver -list` | 起動中のセッション一覧 |
| `vncserver -kill :N` | セッション終了 |
| `vncpasswd` | パスワード変更 |

### Viewer 側 (macOS)

| コマンド | 用途 |
|---|---|
| `/Applications/TigerVNC.app/Contents/MacOS/vncviewer <host>:<port>` | 直接ホスト指定で接続 |
| `open /Applications/TigerVNC.app` | GUI で接続先入力 |
| `vncviewer <host>:<port> &` | バックグラウンド起動 (フルパス使う) |

接続中のショートカット:

| キー | 動作 |
|---|---|
| F8 | TigerVNC メニュー表示 (Send Ctrl-Alt-Del, Fullscreen, Options 等) |
| Cmd+W | ウィンドウを閉じる (接続切断) |

## 設定ファイル

`~/.vnc/` 配下に格納。

| ファイル | 用途 |
|---|---|
| `passwd` | 暗号化されたパスワード |
| `xstartup` | VNC ログイン時に起動するアプリ (通常はデスクトップ環境) |
| `<host>:<display>.log` | 動作ログ |
| `<host>:<display>.pid` | プロセスID |

### xstartup の例 (XFCE 起動)

```sh
#!/bin/sh
unset SESSION_MANAGER
unset DBUS_SESSION_BUS_ADDRESS
exec dbus-launch --exit-with-session startxfce4
```

## ポートとディスプレイ番号

VNC は `5900 + ディスプレイ番号` のポートを使う:

| ディスプレイ | ポート |
|---|---|
| `:0` | 5900 |
| `:1` | 5901 |
| `:2` | 5902 |

このプロジェクトでは:
- `:1` (5901): XFCE デスクトップ
- `:2` (5902): QEMU からのゲスト OS 画面

## セキュリティ注意

- `-localhost no` を付けるとすべての NIC で listen するが、Lima のポートフォワードは 127.0.0.1 のみ → macOS ローカルからしか実質アクセスできない
- パスワードは VNC 専用の弱い形式。本格運用なら SSH トンネル併用が望ましい

## 補足: macOS Screen Sharing との違い

macOS には標準で Screen Sharing.app が付いており `open vnc://...` で簡単に接続できる。
しかし QEMU 内蔵 VNC サーバーには使えない (接続中ローディングのまま進まない)。

| 観点 | QEMU VNC サーバー | macOS Screen Sharing | TigerVNC Viewer |
|---|---|---|---|
| プロトコル | RFB 3.8 (標準準拠・最小実装) | RFB 3.889 (Apple拡張版) | RFB 3.8 (標準準拠) |
| 想定用途 | 開発者の画面転送 | Mac間の高度な画面共有 | 万能 |
| 接続成功 | ❌ ハングする | — | ✅ 安定 |

Screen Sharing は接続時に Apple 独自拡張機能のネゴシエーションを試みるが、
QEMU はそれに応答しないため**ハンドシェイクが進まずローディング状態が続く**。

一方 TigerVNC サーバー (XFCE 用) は長年多様なクライアントと組み合わされてきたため、
Screen Sharing からの Apple 拡張要求にもフォールバック処理ができ、接続できる。

| 接続元 → 接続先 | Screen Sharing | TigerVNC Viewer |
|---|---|---|
| TigerVNC サーバー (5901) | ✅ | ✅ |
| QEMU 内蔵 VNC (5902) | ❌ | ✅ |

→ **QEMU 接続には TigerVNC Viewer 必須**, それ以外は好みでOK。

## 参考

- 公式: <https://tigervnc.org/>
- GitHub: <https://github.com/TigerVNC/tigervnc>
