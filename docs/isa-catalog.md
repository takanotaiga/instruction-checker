# ユーザー空間の整数命令カタログ v1

検査の登録一覧とは別に、公開 ISA 資料から確認対象を選んだ。分母は下記 TSV のデータ行で固定する。開発機の CPU がある拡張を公開していなくても、その拡張をカタログから削除しない。

| ISA | ファイル | base | 拡張 | 合計 |
| --- | --- | ---: | ---: | ---: |
| AArch64 A64 | [arm64.tsv](../catalogs/arm64.tsv) | 123 | 178 | 301 |
| x86-64 long mode | [x86_64.tsv](../catalogs/x86_64.tsv) | 148 | 32 | 180 |

TSV のキーは小文字の `mnemonic`。同一アーキテクチャ内で重複しない。`group` は検索用の分類、`feature` は基準命令群または拡張名。実行可能性は各テストで判定する。`base` はこのツールの分類であり、OS や仮想 CPU が必ず実行を許すという保証はない。カタログと検査 ID の対応は命令名単位で、ビット幅、即値、アドレス指定、アクセス順序、命令の全符号化、例外条件を網羅するという意味ではない。1 件の成功で全形式を検査したことにはならない。未登録と機能非公開によるスキップは区別する。

## 出典と選定

- Arm は [A64 ISA DDI 0602](https://developer.arm.com/documentation/ddi0602/latest/) の [Base Instructions 索引の公開ミラー](https://www.scs.stanford.edu/~zyedidia/arm64/) を使用した。確認した版は `2026-03_rel`、HTML の SHA-256 は `8f625baf88e92d7ccf498dd4ab3444496a1ec5526be8bb2dea9084d055ae242a`。各見出しから括弧書きの形式名を外し、カンマで分けた命令名を小文字にして、選んだ 301 行すべての存在を照合した。ミラーは更新され得る。
- x86 は [Intel XED v2026.11.29 の datafiles](https://github.com/intelxed/xed/tree/65b44abb914477fa25fbe78f0dcc6abd4d6586f1/datafiles) にある `ICLASS` を照合した。近距離制御移行は `call_near` と `ret_near` を `call` と `ret` に対応させた。他の 178 行は小文字化した識別子と直接照合した。XED が扱う IA-32 全体は対象外とした。

どちらの資料も命令名の出現確認に使用した。資料中の各命令の説明、擬似コード、符号化表は収録していない。カタログの選定とグループ分けは手作業で行い、独立して実装した実行ケースの有無で選別していない。

## 収録範囲と別名

- A64 は汎用レジスタの整数演算・フラグ・アドレス生成・制御移行・メモリアクセス・排他命令・基本バリアを対象とする。拡張は CRC32、CSSC、FlagM、FlagM2、HBC、LOR、LRCPC 系、LSE 系を選んだ。`b.cond` と `bc.cond` は条件フィールドごとの別名をまとめる。`cmp` は `subs`、`mul` は `madd`、`cset` は `csinc`、即値の `lsl` は `ubfm`、レジスタの `lsl` は `lslv` の別名として扱う。`mov` は符号化によって `orr`、`add`、`movz`、`movn` などに属する。LSE ではロード結果を破棄する `stadd` などの別名を重複計上しない。順序・バイト・半語接尾辞が専用の命令名を持つ場合は別行にした。
- x86 は汎用レジスタ、整数条件フラグ、近距離分岐、スタック、整数文字列操作、アトミック操作、フェンス、CPU 識別、時刻、乱数、プリフェッチなどを選んだ。`sal` は `shl`、`je` は `jz`、`ja` は `jnbe`。Jcc、CMOVcc、SETcc は XED の条件名ごとに 16 行ずつある。LOCK、REP、REPE、REPNE は接頭辞として扱う。`movsd` と `cmpsd` は文字列命令を指す。GNU アセンブラの `movsl`、`cmpsl` などは Intel の 32 ビット表記に対応する。スタックの `pushf`、`popf` は 16 ビット、`pushfq`、`popfq` は 64 ビットとする。

両 ISA とも浮動小数点、SIMD、行列演算、特権レジスタ、例外発生、デバッグ、暗号、キャッシュや変換テーブルの管理はこの分母に含めない。A64 のポインタ認証、メモリタグ、MOPS、GCS、SME、近年追加された比較分岐など、x86 のセグメント操作、遠距離移行、I/O ポート、TSX、APX なども含めていない。したがってこの分母は、将来の拡張を含む全ユーザー空間 ISA の命令総数ではない。

## 個別に確認した点

- `cpp/isa_control.cpp` は x86-64 の 37 命令名に 57 件を登録する。`call` と `ret`、`enter` と `leave` のような組は同一の短いシーケンスで復帰先やスタック復元を検査する。文字列命令は単要素の前進方向が対象。Rosetta の x86-64 実行で最適化なしと `-O2` の両方を確認した。
- `cpp/isa_rare.cpp` は [LSE128](https://www.scs.stanford.edu/~zyedidia/arm64/ldclrp.html) と [LRCPC3](https://www.scs.stanford.edu/~zyedidia/arm64/ldiapp.html) の 14 命令名を扱う。専用のアセンブラ命令で作成したオブジェクトと、検査用の命令語を `llvm-objdump -d --mattr=+lse128,+rcpc3` で逆アセンブルし、全 16 形式の命令とレジスタを確認した。Linux では [arm64 HWCAP2](https://github.com/torvalds/linux/blob/master/arch/arm64/include/uapi/asm/hwcap.h)、macOS では `sysctlbyname` を照会する。開発機では両拡張とも非公開のため全 32 件が SKIP となった。命令の生成と対応 CPU 上での実行は別々に評価する。これらのケースは 2 レーンのレジスタ・メモリ値を検査し、他スレッドからの可視性やメモリ順序の証明は行わない。
