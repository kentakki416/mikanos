# MikanOS on Apple Silicon

**Apple Silicon Mac (M1〜M4) で、書籍『ゼロからのOS自作入門』(uchan-nos 著、通称みかん本) の自作 OS「MikanOS」を day01〜day30 まで作り切るためのワークスペース兼手順書**

### ▪️ なぜ専用の手順が必要か

書籍は **Ubuntu (x86_64 CPU) の PC** で開発することを前提に書かれている。Apple Silicon Mac は OS も CPU アーキテクチャ (ARM64) も異なるため、そのまま進めると toolchain・ビルドスクリプト・画面表示など多数の箇所で詰まる。本リポジトリはそれらの罠 ([一覧](#6️⃣-apple-silicon-特有の主な罠-既に手順内で対処済)) を回避済みの手順としてまとめたもの。

> Intel Mac / Linux / WSL の方は書籍公式の標準手順に従う方が早いです。本リポジトリは Apple Silicon 環境固有の調整に特化しています。

## 目次

- [1️⃣ どんな環境で動かすのか (3 層構成)](#1️⃣-どんな環境で動かすのか-3-層構成)
  - [▪️ 前提: OS 開発の基本サイクル](#️-前提-os-開発の基本サイクル)
  - [▪️ なぜエミュレータ (QEMU) を使うのか](#️-なぜエミュレータ-qemu-を使うのか)
  - [▪️ なぜ Lima (Ubuntu VM) を使うのか](#️-なぜ-lima-ubuntu-vm-を使うのか)
  - [▪️ なぜ TigerVNC を使うのか](#️-なぜ-tigervnc-を使うのか)
  - [▪️ 3 層構成の全体像](#️-3-層構成の全体像)
  - [▪️ 実機開発との対応関係](#️-実機開発との対応関係)
- [2️⃣ 使うツールと役割](#2️⃣-使うツールと役割)
- [3️⃣ クイックスタート](#3️⃣-クイックスタート)
- [4️⃣ 作業手順](#4️⃣-作業手順)
- [5️⃣ ディレクトリ構成](#5️⃣-ディレクトリ構成)
- [6️⃣ Apple Silicon 特有の主な罠](#6️⃣-apple-silicon-特有の主な罠-既に手順内で対処済)
- [7️⃣ クイックリファレンス](#7️⃣-クイックリファレンス)
- [8️⃣ 用語集](#8️⃣-用語集)
- [9️⃣ 参考](#9️⃣-参考)




## 1️⃣ どんな環境で動かすのか (3 層構成)

### ▪️ 前提: OS 開発の基本サイクル

OS はファームウェア (UEFI BIOS) から直接起動され、マシンを丸ごと占有する。既存 OS 上の「1 つのアプリ」としては動かせないため、伝統的な OS 開発は実機 2 台で回す:

1. **開発用 PC** でソースコードを書き、コンパイルする
2. 実行ファイルを **USB メモリ** に書き込む
3. **試験用 PC** に挿して電源を入れ、動作を確認する

2 台に分けるのは、起動した OS がマシンを占有して開発作業と両立できず、未完成 OS の暴走に開発環境を巻き込まないためである。

### ▪️ なぜエミュレータ (QEMU) を使うのか

**[QEMU](https://www.qemu.org/)** は、パソコン 1 台 (CPU・メモリ・ディスク・画面) を丸ごとソフトウェアで再現するエミュレータ。異なる CPU アーキテクチャの機械語も翻訳しながら実行できる。

利用する理由:

- **Mac 実機では MikanOS が動かせない** — MikanOS は x86_64 向け、Mac は ARM64。QEMU なら Mac の中に「x86_64 の試験用 PC」を用意できる
- **開発サイクルが速い** — 実機は試行のたびに USB 差し替えと再起動が必要だが、QEMU はコマンド 1 発で数秒起動
- **壊しても安全** — 未完成 OS が暴走しても仮想 PC を作り直すだけ

### ▪️ なぜ Lima (Ubuntu VM) を使うのか

**[Lima](https://lima-vm.io/)** は、macOS 上に Linux 仮想マシンを YAML 定義 1 枚 (本リポジトリでは `mikanos.yaml`) から作成・起動・管理できるツール。

利用する理由:

- **書籍のビルド環境が Ubuntu 前提** — [mikanos-build](https://github.com/uchan-nos/mikanos-build) は macOS では動かず、直接 toolchain を作るのは罠が多い。書籍どおりの Ubuntu を VM として用意し、ビルドと QEMU の実行はすべてその中で行う
- **速い** — vz ハイパーバイザで ARM64 版 Ubuntu をほぼネイティブ速度で動かせる
- **ファイル共有が楽** — virtiofs でこのリポジトリを macOS と同じパスのまま VM から使える (macOS で編集 → そのまま VM でビルド)
- **ポート自動フォワード** — VM 内の VNC (5901/5902) に macOS から `127.0.0.1` で接続できる

### ▪️ なぜ TigerVNC を使うのか

**[TigerVNC](https://tigervnc.org/)** は、別マシンの画面をネットワーク越しに表示・操作する VNC の実装の 1 つ。画面を送る「サーバー」と、受信して表示する「Viewer」からなる。

利用する理由:

- **Lima VM にはモニタがない** — VM の中の 2 つの画面 (下表) を macOS に映す手段が必要。Viewer はいわば「試験用 PC のモニタ」になる
- **macOS 標準の Screen Sharing.app では代用できない** — QEMU 内蔵 VNC と相性が悪く「接続中」のままハングする (検証済みの罠)

| 画面 | 配信元 | 接続先 |
|---|---|---|
| VM のデスクトップ (XFCE) | VM 内の TigerVNC サーバー | `127.0.0.1:5901` |
| **QEMU の画面 = 自作 OS の画面** | QEMU 内蔵の VNC サーバー (`-vnc :2`) | `127.0.0.1:5902` |

### ▪️ 3 層構成の全体像

以上を踏まえて、次の 3 層構成をとる:

```
┌─ ① macOS (Apple Silicon / ARM64) ─────────────────────────────────┐
│    役割: ソースコード編集と画面表示のみ。ビルド・実行はしない        │
│    ツール: Homebrew, Lima, TigerVNC Viewer                          │
│                                                                     │
│   ┌─ ② Ubuntu 20.04 VM (ARM64) — Lima で起動 ─────────────────────┐ │
│   │   役割: OS のビルドと実行。書籍が前提とする Ubuntu をここに用意 │ │
│   │   ツール: clang/lld, EDK II, dosfstools/mtools, XFCE, okteta   │ │
│   │                                                                │ │
│   │  ┌─ ③ QEMU が作る仮想 x86_64 PC ──────────────────────────┐   │ │
│   │  │   役割: 自作 OS が実際に動く場所。                       │   │ │
│   │  │   OVMF (UEFI ファームウェア) が BOOTX64.EFI を起動する   │   │ │
│   │  └──────────────────────────────────────────────────────────┘   │ │
│   └────────────────────────────────────────────────────────────────┘ │
└─────────────────────────────────────────────────────────────────────┘
```

### ▪️ 実機開発との対応関係

[基本サイクル](#️-前提-os-開発の基本サイクル)の登場物は、本プロジェクトでは次のように置き換わる:

| 実機での開発 | 本プロジェクトでの対応物 |
|---|---|
| 開発用 PC | macOS + Lima VM (編集は macOS、コンパイルは VM 内) |
| 試験用 PC (x86_64) | QEMU が作る仮想 x86_64 PC |
| 試験用 PC の UEFI BIOS | OVMF |
| USB メモリ (FAT32) | `efi-disk/` ディレクトリ (QEMU が FAT ドライブに見せかける) |
| USB の抜き差し・再起動 | `cp` で `BOOTX64.EFI` を置き直して QEMU 再起動 |
| 試験用 PC のモニタ | TigerVNC Viewer に映る QEMU 画面 |

補足:

- **ファイル共有**: このディレクトリごと virtiofs で VM にマウントしているので、macOS で編集したファイルはそのまま VM 内でビルドできる (同期作業は不要)
- **画面表示**: VM 内の画面は 2 種類あり、どちらも VNC で macOS に表示する
  - VM のデスクトップ (XFCE): `vnc://127.0.0.1:5901` — okteta などの GUI 作業用
  - QEMU の画面 = 自作 OS の画面: TigerVNC Viewer で `127.0.0.1:5902` — OS の動作確認用

## 2️⃣ 使うツールと役割

各 day の作業は、おおよそ次のパイプラインを繰り返すことになる。ツールはこの流れのどこかを担当している:

```
①ソースを書く → ②ビルド → ③起動ディスクに配置 → ④仮想PCで起動 → ⑤画面で確認
  macOS or VM    clang+lld     efi-disk/ 等へ        QEMU + OVMF     TigerVNC Viewer
 (virtiofs共有)  or EDK II    BOOTX64.EFI をコピー    (VM 内)         (macOS 側)
```

| ツール | 役割 (なぜ必要か) | 詳細 |
|---|---|---|
| **【macOS ホスト側】** | | |
| Homebrew | 下記ツールを導入する macOS パッケージマネージャ | — |
| Lima | Ubuntu VM の作成・起動・管理。Apple Silicon ネイティブの vz ハイパーバイザを使うので VM 自体は高速 | [docs/tools/lima.md](docs/tools/lima.md) |
| QEMU | CPU エミュレーター (ホスト側では Lima が内部で利用) | [docs/tools/qemu.md](docs/tools/qemu.md) |
| TigerVNC Viewer | VM 内の画面を macOS に表示する。macOS 標準の Screen Sharing は QEMU の画面と相性が悪くハングするため必須 | [docs/tools/tigervnc.md](docs/tools/tigervnc.md) |
| **【Ubuntu VM 側】** | | |
| Clang / LLD | C ソースを UEFI が実行できる形式 (PE/COFF) へクロスコンパイル・リンクする (day01〜02a 前半) | [docs/tools/clang.md](docs/tools/clang.md) |
| EDK II | UEFI アプリ開発キット。day02a 以降の MikanOS ローダ・カーネルのビルドに必須 | [docs/tools/edk2.md](docs/tools/edk2.md) |
| QEMU (`qemu-system-x86_64`) | 仮想 x86_64 PC を作り、その上で自作 OS を起動する | [docs/tools/qemu.md](docs/tools/qemu.md) |
| OVMF | QEMU 上で動く UEFI ファームウェア。実機の UEFI BIOS に相当し、`BOOTX64.EFI` を見つけて起動する | [docs/tools/ovmf.md](docs/tools/ovmf.md) |
| dosfstools / mtools | UEFI が読める FAT32 形式の起動ディスクを作成・操作する | [docs/tools/fat-tools.md](docs/tools/fat-tools.md) |
| TigerVNC サーバー | VM のデスクトップと QEMU の画面を macOS へ転送する | [docs/tools/tigervnc.md](docs/tools/tigervnc.md) |
| XFCE | GUI アプリを使うための軽量デスクトップ環境 | [docs/tools/xfce.md](docs/tools/xfce.md) |
| okteta | バイナリエディタ。| [docs/tools/okteta.md](docs/tools/okteta.md) |

## 3️⃣ クイックスタート

```bash
# 1. ホスト側ツール導入
brew install lima qemu
brew install --cask tigervnc-viewer

# 2. VM 起動(osdev配下のディレクトリがマウント対象)
limactl start --name=mikanos --tty=false ./mikanos.yaml

# 3. 以降は docs/setup/01-vm-setup.md から順に進める
```

## 4️⃣ 作業手順

| # | 手順 | 内容 | 対応 day |
|---|---|---|---|
| 01 | [VM セットアップ](docs/setup/01-vm-setup.md) | Lima で Ubuntu 20.04 (ARM64) VM 構築 | 準備 |
| 02 | [GUI セットアップ](docs/setup/02-gui-setup.md) | VNC + XFCE で macOS から VM デスクトップに接続 | 準備 |
| 03 | [BOOTX64.EFI を手書き](docs/setup/03-uefi-hello.md) | okteta で PE/COFF バイナリを 1 バイトずつ記述 | day01 |
| 04 | [BOOTX64.EFI 実行 (初回)](docs/setup/04-run-bootx64.md) | QEMU + OVMF で起動して `Hello, world!` 確認 | day01 |
| 05 | [C ソースから clang+lld でビルド](docs/setup/05-c-build.md) | `hello.c` を clang+lld-link でコンパイル・リンク | day02a |
| 06 | [C ビルド版を再実行](docs/setup/06-c-run-bootx64.md) | 旧 QEMU 停止 → ブート位置更新 → 新 QEMU 起動 | day02a |
| 07 | [mikanos ローダを EDK II でビルド](docs/setup/07-mikanos-build.md) | `osbook_day02a` で EDK II + CLANGDWARF で UEFI ローダを生成・起動 | day02a |

## 5️⃣ ディレクトリ構成

```
osdev/
├─ README.md              ← このファイル (索引)
├─ mikanos.yaml           ← Lima VM 定義 (Ubuntu 20.04 ARM64)
├─ efi-disk/              ← QEMU に起動ディスクとして渡すディレクトリ (fat:rw 方式)
│  └─ EFI/BOOT/BOOTX64.EFI
├─ mikanos-build-tools/   ← 公式ビルド環境一式 (mikanos-build のスナップショットを同梱)
├─ mikanos/               ← MikanOS 本体ソース (別 git 管理、my-os ブランチが自分の作業)
├─ git-clone-mikanos-days/ ← 全 day の模範解答 (git 管理外。下記スクリプトで再生成可)
│  ├─ osbook_day02a/
│  ├─ osbook_day02b/
│  └─ ... (osbook_day30 まで 126 個)
├─ scripts/
│  └─ setup-mikanos-days.sh ← git-clone-mikanos-days/ を再生成するスクリプト
└─ docs/
   ├─ setup/              ← 環境構築の作業手順 (番号順)
   │  ├─ 01-vm-setup.md
   │  ├─ 02-gui-setup.md
   │  ├─ 03-uefi-hello.md
   │  ├─ 04-run-bootx64.md
   │  ├─ 05-c-build.md
   │  ├─ 06-c-run-bootx64.md
   │  └─ 07-mikanos-build.md
   ├─ tools/              ← 利用ツールの詳細解説
   │  ├─ lima.md, qemu.md, clang.md, ovmf.md
   │  ├─ edk2.md          ← Apple Silicon 用注意点込み
   │  └─ fat-tools.md, tigervnc.md, xfce.md, okteta.md
   └─ lecture-memo/       ← 書籍の学習メモ
```

## 6️⃣ Apple Silicon 特有の主な罠 (既に手順内で対処済)

このリポジトリの手順を踏めば自動的に回避できますが、何を解決しているかの俯瞰:

| 罠 | 何が起こる | どこで対処 |
|---|---|---|
| Ubuntu 20.04 標準に llvm-14 がない | `No package matching 'llvm-14-dev'` | 手順07 ステップ2 (LLVM 公式 apt) |
| ansible playbook が `~/osbook` 期待 | `dest must be an existing dir` | 手順07 ステップ3 (~/osbook へ実コピー) |
| 古 mikanos DSC が新 EDK II の lib class 未宣言 | `library class [RegisterFilterLib] is not found` | 手順07 ステップ6 |
| EDK II HEAD が CET 命令使用、古 nasm 非対応 | nasm `instruction expected` | 手順07 ステップ7 (`edk2-stable202108`) |
| ARM64 ホスト ld が x86_64 ELF 出力不可 | `ld: unrecognised emulation mode: elf_x86_64` | 手順07 ステップ8 (`TOOL_CHAIN_TAG = CLANGDWARF`) |
| virtiofs マウント上で `sed -i` 失敗 | `couldn't open temporary file` | 各所で `/tmp/` 経由のコピー編集 |
| macOS Screen Sharing が QEMU 画面と相性悪 | 接続中ローディングがハング | TigerVNC Viewer 利用 |
| QEMU 起動が遅い (ARM64 → x86_64 二段エミュ) | ビルド・起動に時間がかかる | 原理上の制約 (許容範囲) |

詳細は各手順ドキュメント末尾のトラブルシュート表参照。

## 7️⃣ クイックリファレンス

### ▪️ VM 操作

```bash
limactl shell mikanos          # VM に入る
limactl shell mikanos -- <cmd> # VM 内でコマンド単発実行
limactl stop  mikanos          # 停止
limactl start mikanos          # 再開
limactl list                   # 状態確認
```

### ▪️ macOS から QEMU 起動画面に接続 (BOOTX64.EFI 実行画面)

```bash
/Applications/TigerVNC.app/Contents/MacOS/vncviewer 127.0.0.1:5902 &
```

**Screen Sharing は使えない** (QEMU 内蔵 VNC と相性悪く、接続中ローディングのままハング)。
TigerVNC Viewer を使うこと (`brew install --cask tigervnc-viewer` で導入)。

## 8️⃣ 用語集

### ▪️ ブート・OS まわり

| 用語 | 正式名称 | 意味 |
|---|---|---|
| **ブートローダー** |  | OSをメインメモリに読み込み、起動させるプログラム-> メインメモリは揮発なので、HDDやSSDにOSを記録する |
| **UEFI BIOS** | Unified Extensible Firmware Interface | ストレージを読み書きする機能が整ったパッケージのようなも |
| **BIOS** | Basic Input/Output System | UEFI 以前の古い世代のファームウェア。今でも互換モードで残る |

<details>
<summary> BIOSの実行フロー</summary>

1. PCの電源が入り、CPUがBIOSの実行を行う（BIOSに格納された機械語プログラムを実行する）
2. BIOSはコンピュータを初期化した後に、接続されているストレージを探索する（そのように作られている）
3. ストレージにある実行可能ファイルをメインメモリにロードして、実行する
</details>

<details>
<summary>BIOSの特徴</summary>

* CPUはメインメモリにロードしたプログラムしか実行できず、メモリは揮発性なので、不揮発性のROMにBIOSを書き込む。
</details>

### ▪️ ファイルシステム

| 用語 | 意味 |
|---|---|
| **FAT32** | 古くからある単純なファイルシステム。UEFI が必ず読める唯一の形式なので ESP は FAT32 で作る (FAT12/16/32 のうち 32bit クラスタ版) |
| **NTFS** | Windows のメイン FS。UEFI は基本読めない |
| **ext4** | Linux のメイン FS。UEFI は基本読めない |

### ▪️ 仮想化・画面転送

| 用語 | 正式名称 | 意味 |
|---|---|---|
| **VNC** | Virtual Network Computing | 別のマシンの画面をネットワーク越しに見て操作する仕組み |
| **RFB** | Remote Frame Buffer | VNC 内部で使われている通信プロトコルの名前 |
| **Lima** | Linux Machines | macOS 上で Linux VM を簡単に動かすためのツール |
| **QEMU** | Quick Emulator | 任意の CPU アーキテクチャを模倣できる仮想化ソフト |
| **virtiofs** | — | VM とホスト OS でファイルを高速共有する仕組み。Lima のマウントで使用 |
| **TigerVNC** | — | 高性能 VNC 実装。サーバーと Viewer の両方が提供されている |

### ▪️ CPU アーキテクチャ

| 用語 | 別名 | 意味 |
|---|---|---|
| **x86_64** | amd64 / Intel 64 | Intel/AMD の 64bit 命令セット。一般的な PC・サーバーの主流。**MikanOS の実行ターゲット** |
| **ARM64** | aarch64 | Apple Silicon, Raspberry Pi 等で使う 64bit 命令セット。**ホスト Mac と Lima VM のアーキテクチャ** |
| **i386** | x86 / IA-32 | 32bit Intel アーキテクチャ (古い) |

> このプロジェクトは **ARM64 上で x86_64 をエミュレート** する三段クロス構成 (macOS ARM64 → Ubuntu ARM64 → QEMU x86_64) のため、書籍の x86_64 ホスト前提と異なる罠がある。

### ▪️ ファイル/ディレクトリ

| 用語 | 意味 |
|---|---|
| **`/EFI/BOOT/BOOTX64.EFI`** | UEFI が自動的に探す起動ファイルパスの規約。ESP のルートからこの名前で配置 |
| **OVMF_CODE.fd** | OVMF の本体コード (読込専用で使う) |
| **OVMF_VARS.fd** | OVMF の変数領域 (書込可、起動ごとに更新される) |

## 9️⃣ 参考

- **書籍**: 『ゼロからのOS自作入門』uchan-nos 著 (2021, マイナビ出版)
- mikanos: <https://github.com/uchan-nos/mikanos>
- mikanos-build: <https://github.com/uchan-nos/mikanos-build>
- OSDev Wiki: <https://wiki.osdev.org/>
- UEFI 仕様: <https://uefi.org/specifications>
- EDK II: <https://github.com/tianocore/edk2>
