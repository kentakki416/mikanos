// ============================================================================
// mikanos UEFI Loader - Main.c (osbook_day02b 相当)
//
// このローダは UEFI 環境下で動作する小さなプログラム。
// 起動時にメモリマップを取得し、それをファイル `\memmap` として保存する。
// 次の day では、ここで得たメモリマップをカーネルに渡して、カーネル本体を
// ロード・実行するように発展する。
// ============================================================================

// ---- UEFI 基本ヘッダ ----
// Uefi.h は EFI_STATUS, EFI_HANDLE, EFI_SYSTEM_TABLE 等の基本型を定義
#include  <Uefi.h>

// UefiLib は Print() 関数 (UEFI 版 printf) を提供
#include  <Library/UefiLib.h>

// gBS (Boot Services のグローバルポインタ) を使うために必要
// gBS は UEFI ファームウェアが提供する「メモリ確保」「プロトコル取得」等の関数集
#include  <Library/UefiBootServicesTableLib.h>

// AsciiSPrint (ASCII 版 sprintf) を使うために必要
#include  <Library/PrintLib.h>

// EFI_LOADED_IMAGE_PROTOCOL (このローダ自身のイメージ情報)
#include  <Protocol/LoadedImage.h>

// EFI_SIMPLE_FILE_SYSTEM_PROTOCOL (FAT ファイルシステム操作)
#include  <Protocol/SimpleFileSystem.h>

// 以下2つは LoadedImage / FileSystem を辿る際に内部で参照される
#include  <Protocol/DiskIo2.h>
#include  <Protocol/BlockIo.h>


// ============================================================================
// メモリマップを保持する構造体
//
// UEFI の GetMemoryMap() は、複数の情報を別々のポインタ引数として返す
// 仕様になっていて呼び出し側が煩雑になる。これを1つの構造体にまとめる
// ためのラッパー。
// ============================================================================
struct MemoryMap {
  UINTN buffer_size;          // バッファ全体のサイズ (確保時に指定)
  VOID* buffer;               // メモリマップを書き込む先のポインタ
  UINTN map_size;             // 実際に書き込まれたメモリマップのサイズ
  UINTN map_key;              // メモリマップを識別する一意の鍵
                              //   (ExitBootServices 呼び出し時の整合性確認用)
  UINTN descriptor_size;      // 1エントリ (EFI_MEMORY_DESCRIPTOR) のバイト数
                              //   UEFI 仕様上 sizeof(EFI_MEMORY_DESCRIPTOR) と
                              //   一致するとは限らないので必ずこの値を使う
  UINT32 descriptor_version;  // ディスクリプタのバージョン番号
};


// ============================================================================
// UEFI からメモリマップを取得して、引数の構造体に書き込む
//
// メモリマップとは「物理アドレス空間のどの範囲が、何の用途で
// 使われているか」を表す情報。OS が起動するとき、どこに自由に
// メモリを使えるかを知るために必要。
// ============================================================================
EFI_STATUS GetMemoryMap(struct MemoryMap* map) {
  // バッファが用意されてなければエラー
  if (map->buffer == NULL) {
    return EFI_BUFFER_TOO_SMALL;
  }

  // 呼び出し時点ではバッファサイズを書き込むべき値として渡し、
  // 戻ってきた時には実際に書き込まれたサイズに更新される
  map->map_size = map->buffer_size;

  // UEFI Boot Services の GetMemoryMap を呼び出す
  // 戻り値は EFI_STATUS (成功なら EFI_SUCCESS)
  return gBS->GetMemoryMap(
      &map->map_size,                       // [in/out] バッファサイズ / 実書き込みサイズ
      (EFI_MEMORY_DESCRIPTOR*)map->buffer,  // [out] 書き込み先
      &map->map_key,                        // [out] メモリマップ識別キー
      &map->descriptor_size,                // [out] 1エントリのバイト数
      &map->descriptor_version);            // [out] エントリ形式のバージョン
}


// ============================================================================
// EFI_MEMORY_TYPE (整数) を人間が読める文字列に変換する
//
// メモリマップの各エントリには「このメモリは何用か」を示す Type が
// 含まれる。例えば EfiConventionalMemory は OS が自由に使ってよい領域、
// EfiACPIReclaimMemory は ACPI テーブルが置かれた領域、など。
//
// ファイルに書き出すときに Type 値だけだと読みづらいので、対応する
// 名前を返す関数。
// ============================================================================
const CHAR16* GetMemoryTypeUnicode(EFI_MEMORY_TYPE type) {
  switch (type) {
    case EfiReservedMemoryType:      return L"EfiReservedMemoryType";       // 予約済み・未使用
    case EfiLoaderCode:              return L"EfiLoaderCode";               // ローダのコード領域
    case EfiLoaderData:              return L"EfiLoaderData";               // ローダのデータ領域
    case EfiBootServicesCode:        return L"EfiBootServicesCode";         // Boot Services のコード
    case EfiBootServicesData:        return L"EfiBootServicesData";         // Boot Services のデータ
    case EfiRuntimeServicesCode:     return L"EfiRuntimeServicesCode";      // Runtime Services のコード
    case EfiRuntimeServicesData:     return L"EfiRuntimeServicesData";      // Runtime Services のデータ
    case EfiConventionalMemory:      return L"EfiConventionalMemory";       // OS が自由に使える領域
    case EfiUnusableMemory:          return L"EfiUnusableMemory";           // ハードウェア故障等で使用不可
    case EfiACPIReclaimMemory:       return L"EfiACPIReclaimMemory";        // ACPI 情報領域 (OS が回収可)
    case EfiACPIMemoryNVS:           return L"EfiACPIMemoryNVS";            // ACPI NVS (回収不可)
    case EfiMemoryMappedIO:          return L"EfiMemoryMappedIO";           // MMIO 領域
    case EfiMemoryMappedIOPortSpace: return L"EfiMemoryMappedIOPortSpace";  // MMIO ポート空間
    case EfiPalCode:                 return L"EfiPalCode";                  // Itanium 用 PAL コード
    case EfiPersistentMemory:        return L"EfiPersistentMemory";         // 不揮発メモリ
    case EfiMaxMemoryType:           return L"EfiMaxMemoryType";            // タイプ列挙の最大値
    default:                         return L"InvalidMemoryType";
  }
}


// ============================================================================
// 取得したメモリマップを CSV 形式でファイルに書き出す
//
// 行フォーマット:
//   Index, Type, Type(name), PhysicalStart, NumberOfPages, Attribute
//
// この出力を後で macOS 側で開いて、メモリ配置を肉眼で確認できる。
// ============================================================================
EFI_STATUS SaveMemoryMap(struct MemoryMap* map, EFI_FILE_PROTOCOL* file) {
  CHAR8 buf[256];   // 1行ぶんの書き込みバッファ
  UINTN len;        // 書き込むバイト数

  // CSV ヘッダ行を書き込む
  CHAR8* header =
    "Index, Type, Type(name), PhysicalStart, NumberOfPages, Attribute\n";
  len = AsciiStrLen(header);
  file->Write(file, &len, header);

  // デバッグ用: バッファアドレスと実際の map_size を画面表示
  Print(L"map->buffer = %08lx, map->map_size = %08lx\n",
      map->buffer, map->map_size);

  // メモリマップの各エントリ (EFI_MEMORY_DESCRIPTOR) を順に処理
  //   注意: descriptor_size は sizeof(EFI_MEMORY_DESCRIPTOR) と
  //         必ずしも一致しないので、iter += descriptor_size で進める
  EFI_PHYSICAL_ADDRESS iter;
  int i;
  for (iter = (EFI_PHYSICAL_ADDRESS)map->buffer, i = 0;
       iter < (EFI_PHYSICAL_ADDRESS)map->buffer + map->map_size;
       iter += map->descriptor_size, i++) {
    EFI_MEMORY_DESCRIPTOR* desc = (EFI_MEMORY_DESCRIPTOR*)iter;

    // 1行ぶんを buf に書式化
    //   %-ls : 左詰めのワイド文字列 (CHAR16*)
    //   %08lx: 16進8桁ゼロ詰め (UINT64)
    //   %lx  : 16進 (UINT64)
    len = AsciiSPrint(
        buf, sizeof(buf),
        "%u, %x, %-ls, %08lx, %lx, %lx\n",
        i,                                  // Index
        desc->Type,                         // Type (整数)
        GetMemoryTypeUnicode(desc->Type),   // Type の名前
        desc->PhysicalStart,                // 物理開始アドレス
        desc->NumberOfPages,                // ページ数 (1 ページ = 4 KiB)
        desc->Attribute & 0xffffflu);       // 属性 (下位 20bit のみ)

    // ファイルに書き込み (Write は &len バイト書き込む)
    file->Write(file, &len, buf);
  }

  return EFI_SUCCESS;
}


// ============================================================================
// ローダが置かれている ESP のルートディレクトリを開く
//
// UEFI ローダは ESP (EFI System Partition) という FAT パーティションから
// 起動される。同じパーティション上にファイルを書き込むには、まず
// 「自分が置かれているデバイス」を特定し、その上の FAT を開き、
// さらにルートディレクトリを開く、という3段階の手続きが必要。
// ============================================================================
EFI_STATUS OpenRootDir(EFI_HANDLE image_handle, EFI_FILE_PROTOCOL** root) {
  EFI_LOADED_IMAGE_PROTOCOL* loaded_image;       // 自身のイメージ情報
  EFI_SIMPLE_FILE_SYSTEM_PROTOCOL* fs;           // FAT ファイルシステム

  // ステップ1: 自分自身 (image_handle) について LoadedImage プロトコルを取得
  //   → loaded_image->DeviceHandle で「自分が置かれているデバイス」が分かる
  gBS->OpenProtocol(
      image_handle,
      &gEfiLoadedImageProtocolGuid,
      (VOID**)&loaded_image,
      image_handle,
      NULL,
      EFI_OPEN_PROTOCOL_BY_HANDLE_PROTOCOL);

  // ステップ2: そのデバイス上の SimpleFileSystem プロトコルを取得 (= FAT ハンドラ)
  gBS->OpenProtocol(
      loaded_image->DeviceHandle,
      &gEfiSimpleFileSystemProtocolGuid,
      (VOID**)&fs,
      image_handle,
      NULL,
      EFI_OPEN_PROTOCOL_BY_HANDLE_PROTOCOL);

  // ステップ3: FAT のルートディレクトリを開く
  fs->OpenVolume(fs, root);

  return EFI_SUCCESS;
}


// ============================================================================
// UEFI のエントリポイント
//
// UEFI ファームウェアからこの関数が呼ばれる (EFIAPI = MS_ABI 呼出規約)。
//
// 引数:
//   image_handle: このプログラム自身を表すハンドル
//   system_table: UEFI が提供するサービス群へのアクセス情報
//
// 戻り値:
//   EFI_SUCCESS で正常終了 (本実装では戻らずに無限ループ)
// ============================================================================
EFI_STATUS EFIAPI UefiMain(
    EFI_HANDLE image_handle,
    EFI_SYSTEM_TABLE* system_table) {

  // まず生存確認のため挨拶 (画面に表示)
  Print(L"Hello, Mikan World!\n");

  // -------- メモリマップ取得 --------
  //   スタック上に 16 KiB のバッファを確保し、構造体に紐付ける
  //   (sizeof(memmap_buf) = 16384)
  CHAR8 memmap_buf[4096 * 4];
  struct MemoryMap memmap = {sizeof(memmap_buf), memmap_buf, 0, 0, 0, 0};
  GetMemoryMap(&memmap);

  // -------- ESP のルートディレクトリを開く --------
  EFI_FILE_PROTOCOL* root_dir;
  OpenRootDir(image_handle, &root_dir);

  // -------- ルート直下に \memmap という新規ファイルを開く (作成) --------
  //   モード: READ | WRITE | CREATE
  //   属性: 0 (通常ファイル)
  EFI_FILE_PROTOCOL* memmap_file;
  root_dir->Open(
      root_dir, &memmap_file, L"\\memmap",
      EFI_FILE_MODE_READ | EFI_FILE_MODE_WRITE | EFI_FILE_MODE_CREATE, 0);

  // -------- メモリマップを CSV としてファイルに書き出す --------
  SaveMemoryMap(&memmap, memmap_file);

  // -------- ファイルを閉じる (バッファをフラッシュ) --------
  memmap_file->Close(memmap_file);

  // 完了メッセージ
  Print(L"All done\n");

  // ここで停止 (次の day でカーネル本体をロードしてジャンプするように発展する)
  while (1);

  return EFI_SUCCESS;
}
