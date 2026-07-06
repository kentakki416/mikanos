# 手順 03: okteta で BOOTX64.EFI を手書き (mikanos book day01)

書籍『ゼロからのOS自作入門』第1章 (1.1〜1.2 節) のアプローチ。
コンパイラを一切使わず、**バイナリエディタ okteta で UEFI 実行ファイル `BOOTX64.EFI` を 1 バイトずつ直接記述する**。

PE/COFF フォーマットを「ヒトの手」で構築することで、UEFI が読み込む実行ファイルの構造を肌で理解することが目的。

## 前提

- 手順 02 完了 (VNC + XFCE デスクトップ + okteta 利用可能)
- 書籍『ゼロからのOS自作入門』を手元に持っている (バイト配列の正解値は書籍参照)

## 1. okteta を起動

VNC 接続中の XFCE ターミナルから:

```bash
okteta &
```

`File → New` で空の新規ファイルを開く。

## 2. PE/COFF ヘッダーを記述

UEFI 実行ファイルは Windows 系の **PE/COFF (Portable Executable / Common Object File Format)** 形式。
最小構成でも以下のセクションを順番に配置する必要がある:

| オフセット | 内容 | 役割 |
|---|---|---|
| `0x00` | DOS ヘッダ (MZ シグネチャ) | 互換性のため最初に `4D 5A`(="MZ") |
| `0x3C` | PE ヘッダへのポインタ | 後続 PE ヘッダの位置 (リトルエンディアン 4 バイト) |
| PE ヘッダ位置 | PE シグネチャ + COFF ヘッダ | `50 45 00 00`(="PE\0\0") + マシン種別 (`64 86`= x86_64) など |
| | Optional ヘッダ (PE32+) | エントリポイント RVA、ImageBase 等 |
| | セクションテーブル | `.text` セクションの位置・サイズ |
| `.text` セクション | 機械語 (UEFI のエントリ処理) | OutputString を呼び出すコード |
| 文字列領域 | `"Hello, world!\r\n"` (UTF-16) | 表示する文字列 |

書籍 p.20〜35 付近にバイト配列の完全な表があるので、それを 1 セルずつ okteta に入力する。

## 3. okteta での入力方法

- **Insert モード** (キーボードの Insert キー) で挿入モードに切替
- 16進セルにフォーカスを置き `01 23 45 ...` のように 2桁ずつ入力
- 行末で自動折り返し
- View → Values Column で 10進/16進/2進 表示切替可能
- ascii 列に直接タイプすると文字列領域 (例: `Hello, world!`) を素早く入力できる

入力ミス防止のコツ:
- 16バイトごとに区切って確認しながら進める
- 書籍と比較しやすいよう、デフォルトの 16 列表示 (View → Bytes per Line) を使う

## 4. 保存

`File → Save As` → ファイル名 `BOOTX64.EFI` を入力。
保存先: `/Users/kentafujimori/workspace/local/osdev/` (macOS と共有のマウント)

> **permission denied が出る場合**: 書き込み権限のある場所 (ホーム / `/tmp/` / 共有マウント) を選ぶ。`/etc/` や `/usr/` 等のシステム領域は不可。

## 5. 出力確認

VM 内ターミナルで:

```bash
cd /Users/kentafujimori/workspace/local/osdev
ls -la BOOTX64.EFI
file BOOTX64.EFI
```

期待する出力:

```
-rw-r--r-- 1 kentafujimori kentafujimori 1536 ... BOOTX64.EFI
BOOTX64.EFI: PE32+ executable (EFI application) x86-64
```

- ファイルサイズ: 書籍通りに記述すれば **1536 バイト**
- `file` コマンドで **PE32+ executable (EFI application)** と表示されればフォーマット正解

## 6. 次のステップ

`/EFI/BOOT/BOOTX64.EFI` として配置し、QEMU + OVMF で起動して `Hello, world!` が出れば成功。

→ [04-run-bootx64.md](./04-run-bootx64.md)

## トラブルシューティング

| 症状 | 原因 / 対処 |
|---|---|
| `file` コマンドが `data` と返す | PE シグネチャまたは DOS ヘッダ位置がズレている。`0x00`=`MZ`、`0x3C`にPEヘッダオフセットを確認 |
| サイズが書籍と違う | セクションサイズ・パディングのずれ。書籍の表を 1 行ずつ照合 |
| 保存時 permission denied | 書き込み権限のある場所に保存 (`~/`, `/tmp/`, 共有マウント) |
| 起動時 UEFI Shell に落ちる | PE/COFF 構造は正しいが、エントリポイントの機械語に問題あり。逆アセンブルして検算 (`objdump -d BOOTX64.EFI`) |

## なぜ手書きする意味があるか

| 学べること |
|---|
| **PE/COFF の構造** がヘッダから順に頭に入る |
| ファームウェアがどのフィールドを見て実行を判断するか分かる |
| バイナリエディタへの慣れ (今後のデバッグで強力な武器に) |
| コンパイラがいかに多くの作業を肩代わりしているかを実感できる |

実用的にはコンパイラを使うべきだが (→ [05-c-build.md](./05-c-build.md))、最初の一歩として手書きしておくと後の理解が段違いに深まる。

## 参考

- 書籍: 『ゼロからのOS自作入門』(uchan-nos 著) 第1章
- PE/COFF 仕様: <https://learn.microsoft.com/en-us/windows/win32/debug/pe-format>
- UEFI 仕様: <https://uefi.org/specifications>
