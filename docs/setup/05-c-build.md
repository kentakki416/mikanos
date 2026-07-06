# 手順 05: C ソースから clang + lld-link でビルド (mikanos book day02a 前半)

手順 03 では okteta で BOOTX64.EFI を手書きしたが、実用的にはコンパイラに任せる。
本手順では C ソース (`hello.c`) を **clang + lld-link** でコンパイル・リンクして同等の `BOOTX64.EFI` を生成する。

ビルドは VM (Ubuntu) 内で完結させる。

## 前提

- 手順 01 完了 (Lima VM 起動済)
- VM 内に `clang` + `lld` 導入済 (未導入なら下記)

```bash
limactl shell mikanos
sudo apt install -y clang lld
```

## 1. ソースファイル `hello.c`

`/Users/kentafujimori/workspace/local/osdev/hello.c`:

```c
#include <stdint.h>

typedef uint16_t CHAR16;
typedef uint64_t UINTN;
typedef void*    EFI_HANDLE;

struct EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL;
typedef UINTN (*EFI_TEXT_STRING)(
    struct EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *This, CHAR16 *String);

typedef struct EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL {
    void *Reset;
    EFI_TEXT_STRING OutputString;
} EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL;

typedef struct {
    char _pad[60];
    EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *ConOut;
} EFI_SYSTEM_TABLE;

UINTN __attribute__((ms_abi))
efi_main(EFI_HANDLE ImageHandle, EFI_SYSTEM_TABLE *SystemTable) {
    SystemTable->ConOut->OutputString(SystemTable->ConOut, L"Hello, World!\r\n");
    while (1) { __asm__("hlt"); }
    return 0;
}
```

ポイント:
- `__attribute__((ms_abi))`: UEFI は Microsoft x64 呼出規約
- `L"..."` は UTF-16 文字列 (`-fshort-wchar` 必須)
- 戻れないので無限ループ + `hlt`

## 2. ビルド

VM 内で実行 (`limactl shell mikanos` 状態):

```bash
cd /Users/kentafujimori/workspace/local/osdev

clang -target x86_64-unknown-windows \
      -ffreestanding -fshort-wchar -mno-red-zone -nostdlib \
      -Wl,-entry:efi_main \
      -Wl,-subsystem:efi_application \
      -fuse-ld=lld-link \
      hello.c -o BOOTX64.EFI
```

## 3. 各オプションの意味

| オプション | 役割 |
|---|---|
| `-target x86_64-unknown-windows` | 出力形式を PE/COFF (UEFI 用) に切替 |
| `-ffreestanding` | 標準ライブラリ依存をオフ (OS なし環境用) |
| `-fshort-wchar` | `wchar_t` を 16bit に。`L"..."` を UTF-16 にするのに必須 |
| `-mno-red-zone` | UEFI 仕様で red zone 禁止 (割り込み破壊回避) |
| `-nostdlib` | libc 等をリンクしない |
| `-Wl,-entry:efi_main` | エントリポイントを `efi_main` に指定 |
| `-Wl,-subsystem:efi_application` | PE ヘッダの Subsystem を `EFI Application (10)` に |
| `-fuse-ld=lld-link` | リンカとして lld-link (PE/COFF 用 lld) を使う |

詳細は [../tools/clang.md](../tools/clang.md) 参照。

## 4. 確認

```bash
file BOOTX64.EFI
# → PE32+ executable (EFI application) x86-64
ls -la BOOTX64.EFI
```

PE32+ EFI application と表示されれば成功。
成果物は共有マウントなので **macOS の Finder からも** `~/workspace/local/osdev/BOOTX64.EFI` として見える。

## 手書き版 (手順 03) との比較

| 観点 | okteta 手書き版 | clang + lld-link 版 |
|---|---|---|
| ソース | バイト列 (約 1500 個の 16進値) | C コード (約 25 行) |
| ファイルサイズ | 1536 バイト (書籍値) | 2,048 バイト (実測。環境により変動) |
| 変更の手間 | 文字列変更でもバイト計算が必要 | C で `L"..."` を書き換えるだけ |
| 学習価値 | PE/COFF 構造を完全に把握できる | C で UEFI を扱えるようになる |
| 実用性 | 試作・学習用 | プロダクション用 |

両方やっておくと「コンパイラが何を肩代わりしているか」が腑に落ちる。

## 次のステップ

ビルドした `BOOTX64.EFI` を QEMU で起動:

→ [06-c-run-bootx64.md](./06-c-run-bootx64.md) (2回目以降の起動手順。初回は [04-run-bootx64.md](./04-run-bootx64.md))

okteta 版と同じ動作 (`Hello, World!` 表示) が確認できれば、コンパイラ経由でも同等のものが作れたということ。

## トラブルシューティング

| 症状 | 原因と対処 |
|---|---|
| `lld-link: command not found` | `sudo apt install -y lld` |
| `unable to find library -llibcmt` | `-nostdlib` 付け忘れ |
| `error: unknown target triple 'x86_64-unknown-windows'` | clang が古い |
| ビルド成功するが QEMU で何も出ない | `EFI_SYSTEM_TABLE._pad[60]` のサイズが UEFI 仕様に合っているか確認 |
