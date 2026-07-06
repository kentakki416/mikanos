# 手順 02: GUI 環境セットアップ (VNC + XFCE)

Lima VM 内に VNC サーバーと XFCE デスクトップを構築し、macOS の Screen Sharing から接続する。

複数 GUI アプリ同時起動・時計やタスクマネージャ等のパネルウィジェット利用が可能になる。

## 構成

```
[macOS] Screen Sharing.app (vnc://127.0.0.1:5901)
    │
    ▼
[VM] TigerVNC (Xvnc :1) → XFCE デスクトップ
        ├─ okteta
        ├─ Terminal
        └─ Clock / CPU Graph パネル
```

## 1. パッケージ導入 (約 500MB / 5-10分)

```bash
limactl shell mikanos
sudo DEBIAN_FRONTEND=noninteractive apt install -y \
  tigervnc-standalone-server \
  xfce4 xfce4-goodies \
  dbus-x11 \
  okteta
```

## 2. VNC パスワード設定

```bash
mkdir -p ~/.vnc
echo "osdev1234" | vncpasswd -f > ~/.vnc/passwd
chmod 600 ~/.vnc/passwd
```

> 初期パスワードは `osdev1234`。変更する場合は `vncpasswd` をインタラクティブ実行。
> Lima のフォワードは 127.0.0.1 のみなので macOS ローカルからしか到達できない。

## 3. xstartup スクリプト作成

VNC ログイン時に XFCE を起動するよう設定。

```bash
cat > ~/.vnc/xstartup <<'EOF'
#!/bin/sh
unset SESSION_MANAGER
unset DBUS_SESSION_BUS_ADDRESS
exec dbus-launch --exit-with-session startxfce4
EOF
chmod +x ~/.vnc/xstartup
```

## 4. VNC サーバー起動

```bash
vncserver :1 -geometry 1600x1000 -localhost no
```

確認:

```bash
vncserver -list
# X DISPLAY #   RFB PORT #   PROCESS ID
# :1            5901         <pid>
```

## 5. macOS から接続

別の macOS ターミナルで:

```bash
open vnc://127.0.0.1:5901
```

Screen Sharing.app が開き、パスワード (`osdev1234`) → XFCE デスクトップ表示。

## 6. GUI アプリ起動例

XFCE のターミナル (Applications → Terminal Emulator) から:

```bash
okteta &                            # バイナリエディタ
okteta /tmp/hello.txt &             # ファイル指定起動
xfce4-taskmanager &                 # タスクマネージャ
```

`&` でバックグラウンド実行 → 複数アプリ並列起動可。

## 7. パネルへのウィジェット追加

パネル右クリック → **Panel → Add New Items** から:

- Clock (時計)
- CPU Graph (CPU使用率グラフ)
- System Load Monitor (CPU/メモリ/SWAP/ネット)
- Workspace Switcher (仮想デスクトップ切替)

## 書き込み先の注意 (permission denied 対策)

書き込み可能な場所:

| パス | 用途 |
|---|---|
| `~/` | 個人ファイル |
| `/tmp/` | 一時ファイル (再起動で消える) |
| `/Users/kentafujimori/workspace/local/osdev/` | macOS と共有 |

システムファイル (`/etc/`, `/usr/`, `/var/`) は root 権限必要:

```bash
xhost +local:
sudo -E okteta /path/to/system/file
xhost -local:
```

## トラブルシューティング

| 症状 | 対処 |
|---|---|
| 接続できない | VM内 `vncserver -list` → 止まってたら再起動 |
| 画面真っ黒 | `cat ~/.vnc/lima-mikanos:1.log` でエラー確認 |
| 解像度変更 | `vncserver -kill :1 && vncserver :1 -geometry 1920x1080 -localhost no` |

## VM 再起動時

`limactl stop && start` で VNC サーバーは止まる。再開後に `vncserver :1 -geometry 1600x1000 -localhost no` を再実行。
