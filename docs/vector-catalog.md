# SIMD・浮動小数点命令カタログ v1

実行関数の一覧から独立して、公開 ISA 資料の命令名を分類した。以下の表は検査対象となる命令名の数を示す。実行例の数、実行済みの数、成功した数はそれぞれ別に集計する。

| 対象 | 基準命令群 | 拡張 | 合計 |
| --- | ---: | ---: | ---: |
| [A64 SIMD](../catalogs/simd_arm64.tsv) | 273 | 635 | 908 |
| [A64 FP](../catalogs/fp_arm64.tsv) | 42 | 6 | 48 |
| [x86-64 SIMD](../catalogs/simd_x86_64.tsv) | 138 | 597 | 735 |
| [x86-64 FP](../catalogs/fp_x86_64.tsv) | 124 | 89 | 213 |

各 TSV の `mnemonic` は、そのファイル内で一意のキーとする。`group` は収録した命令群、`feature` は拡張の分類に使う。複数の形式や拡張に共通する命令名には一つの分類を割り当てる。分類値だけで実行可否は決めない。実際に使う形式に合わせて CPU と OS の対応可否を検査する。機能非公開や未実装の項目も分母に残す。

## AArch64

[Arm A64 DDI 0602](https://developer.arm.com/documentation/ddi0602/latest/) の [SIMD and Floating-point](https://www.scs.stanford.edu/~zyedidia/arm64/fpsimdindex.html) と [SVE](https://www.scs.stanford.edu/~zyedidia/arm64/sveindex.html) の公開索引を参照した。参照版はどちらも `2026-03_rel`。ミラー更新後の再照合用に HTML の SHA-256 を記録する。

| 索引 | SHA-256 |
| --- | --- |
| SIMD and Floating-point | `e993e4de998a0a42610225716cedddbed24750c83e78fffccd83a82c506f86a0` |
| SVE | `e85855af163c4f81b4036d590d06f65f055f7aaeb87c529baa93cf2f3c52bb87` |

見出しの括弧内の説明を外してカンマ区切りの命令名を小文字にし、別名として記載された見出しを除いた。即値・レジスタ指定などの形式違いは一つにまとめた。

- **FP** は固定長のスカラー浮動小数点命令を扱う。主に `_float` の命令ページと `fjcvtzs` から抽出した。拡張分は BF16、FRINTTS、JSCVT の命令名。
- **固定長 SIMD** は Advanced SIMD と SIMD/FP レジスタのメモリ転送を含む 318 行。整数と浮動小数点の両方を扱い、Advanced SIMD に固有のスカラー形式も含める。例えば `fadd` はベクトル演算とスカラー演算を異なる TSV に置く。拡張分の 45 行には DotProd、BF16、FP8、LRCPC3 などを含む。
- **可変長 SIMD** は `sve.` で始まる 590 行。固定長と名前の同じ命令を区別し、SVE の浮動小数点命令もこの群で数える。`CMP<cc>`、`FAC<cc>`、`FCM<cc>`、`FRINT<r>` は対応ページのアセンブリ表記で展開した。`sve_family` は SVE2 やその後の拡張を含む索引の分類で、初代 SVE だけで実行できる保証はない。

専用の暗号命令群、行列積命令、SME、タグ付きメモリ転送、浮動小数点アトミック操作などはこの版の対象外。固定長の `pmull` と `pmull2` は通常の 8 ビット多項式積の形式を基準群に含める。

## x86-64

[Intel XED v2026.11.29](https://github.com/intelxed/xed/tree/65b44abb914477fa25fbe78f0dcc6abd4d6586f1/datafiles) のデータファイルから `ICLASS`、`EXTENSION`、`ISA_SET` を照合した。XED のリリースコミットは `65b44abb914477fa25fbe78f0dcc6abd4d6586f1`。

- **基準群** は x87、MMX、SSE、SSE2。FP の 124 行は x87 の 86 行、FXSAVE/FXRSTOR 系の 4 行、スカラー単精度・倍精度と MXCSR 操作の 34 行からなる。パック演算、マスク、レジスタ転送などは SIMD に置く。整数文字列操作と同名の `movsd`、`cmpsd` は FP 側では XMM 形式を指す。
- **拡張群** は SSE3、SSSE3、SSE4.1、SSE4.2、AVX、AVX2、FMA、F16C と AVX-512 の F・CD・BW・DQ を扱う。XED の `AVX512*_SCALAR` は FP 側、マスクレジスタ演算は SIMD 側に置く。同一名が VEX と EVEX にある場合は先行の形式を優先し、幅だけの相違は重複計上しない。`paddb` と `vpaddb` のように命令名自体が変わる場合は別行とする。
- 内部区別用の `_XMM`、`_SSE4`、`_C5` と一部の文字列比較命令名の末尾の `64` を取り除いた。待機付き x87 の複合表記、旧世代互換 NOP、非公開の歴史的形式は別行にしていない。既存の整数カタログにあるフェンス、プリフェッチ、CRC32、POPCNT はここで再集計しない。

AVX-512 の上記以外の個別拡張、AVX10、AMX、専用の暗号命令、3DNow!、XOP、FMA4、SSE4a などはこの版に含まれない。カタログ全件に成功しても、未収録の ISA、全オペランド幅、全ての命令エンコーディング、丸め・例外・マスク条件の全組合せまで検証したことにはならない。

## 追加検査の再確認

- `cpp/vector_extra.cpp` では転送、マスク、文字列比較、縮小変換を扱う。AVX 以降では CPUID の拡張ビットと OSXSAVE、XCR0 の有効な状態を確認してから実行する。非一時ストアの後は SFENCE を実行する。
- `cpp/vector_svemem.cpp` は SVE 系メモリ命令の 89 名に対して 176 件を登録する。通常の LDR と STR を除く 87 名は述語の全有効と全無効で個別に実行する。実行時のベクトル長から、バイト列のインターリーブ、反復、符号拡張、非書き込み領域の期待値を計算する。プリフェッチは実行後の値の保持のみを確認し、キャッシュの状態は測定しない。初回フォールトと非フォールトのロードには有効なアドレスを使う。
- SVE の各検査行には命令語とアセンブリ表記を併記した。Apple Clang による arm64 ビルド後、`xcrun llvm-objdump -d --mattr=+sve2p1,+f64mm` で 89 語の数値と命令名を照合した。手元の macOS に SVE の公開はなく、これらの行は SKIP。命令語の照合と実行による値の検証は別に扱う。
