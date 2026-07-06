# EDK II (TianoCore EDK II)

## 概要

**UEFI ファームウェアと UEFI アプリケーションを開発するための公式開発キット**。
Intel が始めた TianoCore プロジェクトのオープンソース実装で、現在 UEFI フォーラム公認の参照実装。

「UEFI を扱う標準ツールチェーンの一式」と捉えるのが分かりやすい:

```
EDK II (約 500MB のリポジトリ)
├─ MdePkg, MdeModulePkg          UEFI 基盤ライブラリ群 (ヘッダ + 実装)
├─ BaseTools                     ビルドツール (build コマンド等)
├─ ShellPkg                      UEFI Shell のソースコード
├─ NetworkPkg / FatPkg / ...     ネットワーク、FAT、各種プロトコル実装
└─ OvmfPkg                       QEMU 向けUEFI実装 → ビルド成果物が OVMF
```

## このプロジェクトでの役割

| 段階 | EDK II の必要性 |
|---|---|
| 手順 03〜06 (Hello World) | **不要** (clang + lld だけで完結) |
| **手順 07 以降 (mikanos 本体)** | **必須**。mikanos のブートローダ部分が EDK II の `MdePkg` 等を `#include` してビルドされる |
| 独自 OS の本格開発 | UEFI Boot Services をフル活用するなら必須 |

書籍『ゼロからのOS自作入門』第3章のブートローダ実装から登場する。

## OVMF との関係 (混同しやすい)

```
EDK II   …… UEFI 開発キット (ソース + ツール)
   │
   │ ビルド (OvmfPkg をターゲットに)
   ↓
OVMF     …… QEMU で動かす UEFI ファームウェアバイナリ (OVMF_CODE.fd など)
```

| 用語 | 何か |
|---|---|
| **EDK II** | 開発キット (ソース・ツール一式) |
| **OVMF** | EDK II からビルドした「QEMU 用 UEFI ファームウェアの実行ファイル」 |
| **TianoCore** | EDK II を含むプロジェクト全体の名前 |

Ubuntu の `apt install ovmf` で入るのはビルド済みの OVMF バイナリだけで、EDK II 開発キット本体は含まれない。

## インストール

### 推奨: mikanos-build 経由 (書籍流儀)

公式ビルドスクリプトが EDK II を `~/edk2` に clone してビルド設定まで自動でやってくれる:

```bash
cd /Users/kentafujimori/workspace/local/osdev/mikanos-build-tools/devenv
ansible-playbook -K -i ansible_inventory ansible_provision.yml
```

15-20 分で `~/edk2` と `~/osbook/devenv` (ビルド補助スクリプト群) が用意される。
詳細は [../setup/07-mikanos-build.md](../setup/07-mikanos-build.md) を参照。

### 手動 clone (上級者向け)

```bash
cd ~
git clone https://github.com/tianocore/edk2.git
cd edk2
git submodule update --init      # 各種サブモジュール取得
make -C BaseTools                # BaseTools をネイティブビルド
source edksetup.sh               # 環境変数設定 (PATH, EDK_TOOLS_PATH 等)
```

## ディレクトリ構成 (clone 直後)

```
edk2/
├─ BaseTools/         ビルドツール (build コマンド本体・C実装)
├─ Conf/              ビルド設定 (target.txt, tools_def.txt)
├─ MdePkg/            UEFI 仕様準拠のヘッダ・基本ライブラリ
├─ MdeModulePkg/      UEFI ドライバ・サービス実装
├─ OvmfPkg/           QEMU 向け UEFI 実装
├─ ShellPkg/          UEFI Shell
├─ ArmPkg/, ArmPlatformPkg/ ...   各 CPU/プラットフォーム用
└─ edksetup.sh        環境変数セットアップスクリプト
```

mikanos の場合、書籍指定の手順で `MikanLoaderPkg/` というディレクトリを `edk2/` 配下に置き、そこをビルドターゲットにする。

## 主要コマンド

| コマンド | 用途 |
|---|---|
| `source edksetup.sh` | 環境変数設定 (シェルセッションごと) |
| `build` | `target.txt` の設定で UEFI モジュールをビルド |
| `build -p OvmfPkg/OvmfPkgX64.dsc -a X64` | OVMF (X64) をビルド |
| `build -p MikanLoaderPkg/MikanLoaderPkg.dsc -a X64` | mikanos のブートローダをビルド |

## Apple Silicon (ARM64) ホストで使う際の注意

書籍は **Ubuntu x86_64** を前提としており、Apple Silicon 上の Ubuntu ARM64 Lima VM では
クロスビルド (ARM64 → x86_64) のため複数の罠がある。

### 罠 1: toolchain は `CLANG38` ではなく `CLANGDWARF` を使う

書籍は `CLANG38` を指定するが、その吐く x86_64 ELF を ARM64 ホストの `/usr/bin/ld` が
リンクできず `unrecognised emulation mode: elf_x86_64` で失敗する。

EDK II 同梱の **`CLANGDWARF`** toolchain は `-fuse-ld=lld` が既に設定されており、
lld が x86_64 出力できるためそのまま使える:

```
# Conf/target.txt
TOOL_CHAIN_TAG = CLANGDWARF
```

### 罠 2: EDK II HEAD は CET 命令を含み、古 nasm でビルド不可

EDK II HEAD の `BaseLib` には CET (Control-flow Enforcement) 命令 `rdsspq` / `incsspq`
が含まれるが、Ubuntu 20.04 の nasm はこれを認識できない。

書籍と同時期 (2021年) の安定版にダウングレード:

```bash
cd ~/edk2
git checkout edk2-stable202108
git submodule update --init
make -C BaseTools clean && make -C BaseTools
```

### 罠 3: 古 mikanos DSC は新 EDK II の `RegisterFilterLib` を宣言していない

`MikanLoaderPkg.dsc` の `[LibraryClasses]` に1行追加が必要:

```
RegisterFilterLib|MdePkg/Library/RegisterFilterLibNull/RegisterFilterLibNull.inf
```

### 罠 4: virtiofs マウント上で `sed -i` 失敗

DSC が共有マウント (`/Users/.../osdev/`) 上にあると `sed -i` が temp file 作成不可。
`/tmp/` 経由で編集してから戻す:

```bash
cp 共有マウントのファイル /tmp/foo
sed -i ... /tmp/foo
cp /tmp/foo 共有マウントのファイル
```

### まとめ表

| 罠 | 症状 | 対処 |
|---|---|---|
| toolchain | `ld: unrecognised emulation mode: elf_x86_64` | `TOOL_CHAIN_TAG = CLANGDWARF` |
| nasm CET | `LongJump.iii: instruction expected` | `git checkout edk2-stable202108` |
| RegisterFilterLib | `library class [RegisterFilterLib] is not found` | DSC に1行追加 |
| virtiofs sed | `sed: couldn't open temporary file` | `/tmp/` 経由で編集 |

実際のビルド手順は [../setup/07-mikanos-build.md](../setup/07-mikanos-build.md) を参照。

## 学習リソース

| リソース | 用途 |
|---|---|
| 書籍『ゼロからのOS自作入門』第3章 | EDK II を使ったブートローダ作成の最短ルート |
| `MdePkg/Include/Uefi/Spec/UefiSpec.h` | UEFI Boot Services の型定義 |
| <https://uefi.org/specifications> | UEFI 仕様書 (PDF) |
| <https://tianocore-docs.github.io/> | EDK II 公式ドキュメント |

## 参考

- TianoCore: <https://www.tianocore.org/>
- EDK II GitHub: <https://github.com/tianocore/edk2>
- UEFI 仕様: <https://uefi.org/specifications>
