# XFCE

## 概要

軽量・高速なオープンソースのデスクトップ環境。
GNOME や KDE に比べてリソース消費が圧倒的に少なく、VM 上の開発環境に向いている。

## このプロジェクトでの役割

VNC 越しに macOS から触る Linux デスクトップ。
複数の GUI アプリ (okteta, ターミナル, etc.) を並べて使い、タスクバーに時計・CPU グラフなどのウィジェットを常駐させる役割。

## インストール

```bash
# Ubuntu VM 内
sudo apt install xfce4 xfce4-goodies dbus-x11
```

| パッケージ | 内容 |
|---|---|
| `xfce4` | デスクトップ本体 (パネル, ウィンドウマネージャ, ファイラ等) |
| `xfce4-goodies` | 追加ウィジェット集 (時計, CPU グラフ, タスクマネージャ等) |
| `dbus-x11` | XFCE 内の GTK アプリ動作に必要 |

## 起動

VNC の `xstartup` から呼ばれる:

```sh
exec dbus-launch --exit-with-session startxfce4
```

直接起動するなら:

```bash
startxfce4
```

ただし X サーバー (Xorg or VNC のXvnc) が必要。

## 主要構成要素

| コンポーネント | 役割 |
|---|---|
| **xfce4-panel** | 画面上下のバー (タスクバー、メニュー、ウィジェット) |
| **xfwm4** | ウィンドウマネージャ (タイトルバー、リサイズ等) |
| **xfdesktop** | デスクトップ背景 + 右クリックメニュー |
| **Thunar** | ファイルマネージャ |
| **xfce4-terminal** | ターミナルエミュレータ |

## パネルへのウィジェット追加

パネルを右クリック → **Panel → Add New Items** から:

| ウィジェット | 用途 |
|---|---|
| **Clock** | 時計 (デジタル/アナログ切替可) |
| **CPU Graph** | CPU 使用率のリアルタイムグラフ |
| **System Load Monitor** | CPU/メモリ/ネット負荷 |
| **Workspace Switcher** | 仮想デスクトップ切替 |
| **Notification Area** | システムトレイ |

## 設定の保存場所

`~/.config/xfce4/` 配下に保存。VM 削除しない限り永続化される。

## 参考

- 公式: <https://www.xfce.org/>
- ドキュメント: <https://docs.xfce.org/>
