# 手順 07: mikanos のブートローダを EDK II でビルド (osbook_day02a)

書籍『ゼロからのOS自作入門』(uchan-nos 著) 第2章相当 (`osbook_day02a` タグ) の
**EDK II ベースの UEFI ブートローダ**を Lima VM 内でビルドし、QEMU で実行する。

> Apple Silicon (ARM64) + Ubuntu 20.04 ARM64 + EDK II という非標準構成のため、
> 書籍記載通りでは動かない箇所が多い。本手順は実機検証済みのワークアラウンド込み。

## 前提

- 手順 01〜06 完了 (Lima VM + GUI + Hello World UEFI 動作確認まで)
- VM 内に `git`, `ansible`, `wget` 導入済 (Lima 初回プロビジョニングで導入済)

## ステップ概要

| # | 内容 | 詰まりやすさ |
|---|---|---|
| 1 | mikanos-build と mikanos を clone | 易 |
| 2 | LLVM 14 を公式 apt リポジトリから導入 | ★ |
| 3 | `~/osbook` を実コピーで作成 | ★ |
| 4 | ansible-playbook で EDK II・ライブラリ導入 (15-20分) | 普通 |
| 5 | mikanos を `osbook_day02a` タグに checkout | 易 |
| 6 | `MikanLoaderPkg.dsc` に `RegisterFilterLib` 追加 | ★★ |
| 7 | EDK II を `edk2-stable202108` に切替 | ★ |
| 8 | toolchain を `CLANGDWARF` に設定してビルド | ★★ |
| 9 | 成果物 `Loader.efi` を efi-disk に配置 → QEMU 実行 | 易 |

★ = ARM64 ホスト特有の罠

## 1. mikanos-build と mikanos を clone

```bash
limactl shell mikanos
cd /Users/kentafujimori/workspace/local/osdev
git clone https://github.com/uchan-nos/mikanos-build.git mikanos-build-tools
git clone https://github.com/uchan-nos/mikanos.git
```

> 本リポジトリでは clone 済み (`mikanos-build-tools/`, `mikanos/` が既にあればスキップ)。

## 2. LLVM 14 導入 (★ ARM64 罠その1)

ansible-playbook が `llvm-14-dev`, `clang-14`, `lld-14` を要求するが、
**Ubuntu 20.04 標準リポジトリにはない**。LLVM 公式 apt 経由で入れる:

```bash
cd /tmp
wget https://apt.llvm.org/llvm.sh
chmod +x llvm.sh
sudo ./llvm.sh 14
```

5-10分・約 400MB。完了確認:

```bash
dpkg -l | grep llvm-14-dev
```

## 3. `~/osbook` を実コピーで作成 (★ ARM64 罠その2)

playbook や `buildenv.sh` は `$HOME/osbook` 配下にファイルがある前提で動く。
リポジトリの `mikanos-build-tools` を**実コピー**して用意する (symlink は使わない方針):

```bash
cp -r /Users/kentafujimori/workspace/local/osdev/mikanos-build-tools ~/osbook
ls ~/osbook/devenv/   # 中身が見えればOK
```

> リポジトリ側の `mikanos-build-tools` を更新したときは `rm -rf ~/osbook` してコピーし直す。

## 4. ansible-playbook で EDK II・ライブラリ導入 (15-20分)

`ansible_provision.yml` は **`devenv/` サブディレクトリ**にある (mikanos-build-tools 直下ではない点に注意):

```bash
cd ~/osbook/devenv
ansible-playbook -K -i ansible_inventory ansible_provision.yml
# BECOME password: → 空 Enter (Lima はパスワードなし sudo)
```

導入されるもの:
- EDK II (UEFI 開発キット) → `~/edk2`
- Newlib, libc++, FreeType (ビルド済みバイナリ) → `~/osbook/devenv/x86_64-elf`
- llvm-14 系の alternatives 設定

成功判定: `PLAY RECAP` で `failed=0` であること。

## 5. mikanos を osbook_day02a タグに checkout

```bash
cd /Users/kentafujimori/workspace/local/osdev/mikanos
git checkout osbook_day02a
ls   # MikanLoaderPkg/ が見えればOK
```

day02a 時点では `MikanLoaderPkg/Main.c` が最小の UEFI Hello World:

```c
#include <Uefi.h>
#include <Library/UefiLib.h>
EFI_STATUS EFIAPI UefiMain(
    EFI_HANDLE image_handle, EFI_SYSTEM_TABLE *system_table) {
  Print(L"Hello, Mikan World!\n");
  while (1);
  return EFI_SUCCESS;
}
```

## 6. MikanLoaderPkg.dsc に RegisterFilterLib を追加 (★★ ARM64 罠その3)

edk2-stable202108 以降の EDK II では `BaseLib` がライブラリクラス `RegisterFilterLib` を消費するが、
mikanos の `MikanLoaderPkg.dsc` には宣言がないため `error 4000` で失敗する。

まず適用済みか確認 (**本リポジトリの mikanos/ には適用済み**。出力があればこのステップはスキップ):

```bash
grep RegisterFilterLib /Users/kentafujimori/workspace/local/osdev/mikanos/MikanLoaderPkg/MikanLoaderPkg.dsc
```

未適用の場合、`UefiRuntimeServicesTableLib` の次の行に1行追加する:

```bash
DSC=/Users/kentafujimori/workspace/local/osdev/mikanos/MikanLoaderPkg/MikanLoaderPkg.dsc

# virtiofs マウント上では sed -i が temp file 作成不可なので /tmp 経由
cp "$DSC" /tmp/MikanLoaderPkg.dsc
sed -i "/UefiRuntimeServicesTableLib/a\\  RegisterFilterLib|MdePkg/Library/RegisterFilterLibNull/RegisterFilterLibNull.inf" /tmp/MikanLoaderPkg.dsc
cp /tmp/MikanLoaderPkg.dsc "$DSC"
```

追加後 `[LibraryClasses]` ブロック末尾はこうなる:

```
  UefiRuntimeServicesTableLib|MdePkg/Library/UefiRuntimeServicesTableLib/UefiRuntimeServicesTableLib.inf
  RegisterFilterLib|MdePkg/Library/RegisterFilterLibNull/RegisterFilterLibNull.inf
```

## 7. EDK II を edk2-stable202108 に切替 (★ ARM64 罠その4)

EDK II HEAD は CET (Control-flow Enforcement) 命令 `rdsspq` / `incsspq` を
BaseLib のアセンブリで使用するが、Ubuntu 20.04 の **nasm が認識できない**ためビルド失敗する。
書籍と同時期 (2021年) の安定版に固定:

```bash
cd ~/edk2
git checkout edk2-stable202108
git submodule update --init
make -C BaseTools clean
make -C BaseTools          # 数分
rm -rf Build               # 旧ビルド成果物を一掃
```

BaseTools の Tests でエラーが出ても本体バイナリが揃っていれば問題なし
(`ls ~/edk2/BaseTools/Source/C/bin/` で GenFw, GenFv 等が見えれば OK)。

## 8. toolchain を CLANGDWARF に設定してビルド (★★ ARM64 罠その5)

書籍は CLANG38 を使うが、その出力する x86_64 ELF を **Ubuntu ARM64 の `/usr/bin/ld` がリンクできない**:

```
/usr/bin/ld: unrecognised emulation mode: elf_x86_64
```

EDK II には別の clang ベース toolchain **`CLANGDWARF`** があり、
こちらは `-fuse-ld=lld` が既に設定済みで lld が x86_64 を出力できる。これに切り替える:

```bash
cd ~/edk2
source edksetup.sh

# Conf/target.txt を編集
sed -i \
  -e "s|^ACTIVE_PLATFORM.*|ACTIVE_PLATFORM       = MikanLoaderPkg/MikanLoaderPkg.dsc|" \
  -e "s|^TARGET_ARCH.*|TARGET_ARCH           = X64|" \
  -e "s|^TOOL_CHAIN_TAG.*|TOOL_CHAIN_TAG        = CLANGDWARF|" \
  Conf/target.txt

# MikanLoaderPkg を edk2 に実コピーで組み込み (symlink は使わない方針)
rm -rf ./MikanLoaderPkg
cp -r /Users/kentafujimori/workspace/local/osdev/mikanos/MikanLoaderPkg ./MikanLoaderPkg

# ビルド環境セットアップ → ビルド
source ~/osbook/devenv/buildenv.sh
build
```

成功時最終行に `- Done -` と表示される。成果物パス:

```
~/edk2/Build/MikanLoaderX64/DEBUG_CLANGDWARF/X64/Loader.efi
```

`file Loader.efi` で `PE32+ executable (EFI application) x86-64` と出れば OK。

> **2 回目以降のビルドは `bash scripts/build-loader.sh` 1 発でよい**。
> mikanos/MikanLoaderPkg の再コピー → build → efi-disk への配置まで自動で行われる
> (実コピー方式の「編集が反映されない」弱点はこのスクリプトが塞ぐ)。

## 9. efi-disk に配置 → QEMU で実行

```bash
cp ~/edk2/Build/MikanLoaderX64/DEBUG_CLANGDWARF/X64/Loader.efi \
   /Users/kentafujimori/workspace/local/osdev/efi-disk/EFI/BOOT/BOOTX64.EFI

# 旧 QEMU 停止 (もし残っていれば)
sudo pkill -9 -x qemu-system-x86 || true

# QEMU 起動
cp /usr/share/OVMF/OVMF_VARS.fd /tmp/OVMF_VARS.fd
qemu-system-x86_64 -m 256M \
  -drive if=pflash,format=raw,readonly=on,file=/usr/share/OVMF/OVMF_CODE.fd \
  -drive if=pflash,format=raw,file=/tmp/OVMF_VARS.fd \
  -drive format=raw,file=fat:rw:/Users/kentafujimori/workspace/local/osdev/efi-disk \
  -vnc :2 -daemonize
```

macOS から:

```bash
/Applications/TigerVNC.app/Contents/MacOS/vncviewer 127.0.0.1:5902 &
```

期待される画面:

```
BdsDxe: failed to load Boot0001 "...DVD-ROM..." Not Found
BdsDxe: loading  Boot0002 "...HARDDISK..."
BdsDxe: starting Boot0002 "...HARDDISK..."
Hello, Mikan World!         ← Main.c の Print 出力
```

## 3 つの BOOTX64.EFI 比較

これまでに作った 3 種類の比較:

| 由来 | サイズ | 表示文字列 | 手順 |
|---|---|---|---|
| okteta 手書き | 1,536 B | `Hello, world!` | 03 |
| C + clang + lld-link | 2,048 B | `Hello, World!` | 05 |
| **EDK II (UefiLib::Print)** | **約 6〜8 KB (ビルドにより変動)** | **`Hello, Mikan World!`** | **本手順** |

EDK II 版が大きいのは UefiLib などのライブラリも内包するため。
代わりに `Print(L"%d", value)` のような書式化文字列が使える。

## トラブルシューティング

| エラー | 原因 | 対処 |
|---|---|---|
| `the playbook: ansible_provision.yml could not be found` | mikanos-build-tools 直下に存在しない | `cd mikanos-build-tools/devenv` してから実行 |
| `No package matching 'llvm-14-dev'` | Ubuntu 20.04 標準に llvm-14 なし | 公式 apt リポジトリ追加 (ステップ 2) |
| `dest '/home/.../osbook/devenv' must be an existing dir` | playbook 期待パスと clone 場所が違う | `~/osbook` を実コピーで作成 (ステップ 3) |
| `library class [RegisterFilterLib] is not found` | EDK II が新 lib class を要求 | DSC に1行追加 (ステップ 6) |
| nasm `instruction expected` (`rdsspq` 等) | EDK II HEAD の CET 命令を古 nasm が扱えない | `edk2-stable202108` に切替 (ステップ 7) |
| `ld: unrecognised emulation mode: elf_x86_64` | ARM64 ホストの ld が x86_64 出力不可 | toolchain を `CLANGDWARF` に変更 (ステップ 8) |
| `sed: couldn't open temporary file` | virtiofs マウント上で sed -i が temp file 作成不可 | `/tmp/` 経由でコピー編集後に戻す |
| QEMU 起動遅い | Apple Silicon → ARM64 Linux → x86_64 の二段エミュ | 原理上の遅さ。実用上問題なし |

## 参考

- 書籍: 『ゼロからのOS自作入門』(uchan-nos 著) 第2章
- mikanos: <https://github.com/uchan-nos/mikanos>
- mikanos-build: <https://github.com/uchan-nos/mikanos-build>
- EDK II tags: <https://github.com/tianocore/edk2/tags>
- EDK II Build Spec: <https://edk2-docs.gitbook.io/edk-ii-build-specification/>
