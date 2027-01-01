# instruction-checker (ic)

Hypervisor や JIT 上のユーザー空間で、C++20 のコードが期待値どおりに動くかを調べる Rust CLI です。同じバイナリをホストとゲストの両方で実行し、ケース名ごとに結果を比較できます。

## インストールと実行

Rust stable（Edition 2024 対応）、Cargo、C++20 対応のコンパイラと標準ライブラリを使用します。macOS は Xcode Command Line Tools、Ubuntu 24.04 は g++ を想定しています。

```sh
cargo install --path . --locked
ic check cpp --csv --show --jobs 4 --batch-size 64
```

インストールせずに試す場合は `cargo run --release -- check cpp --csv --show` で実行できます。

| コマンド | 動作 |
| --- | --- |
| `ic probes cpp` | ビルド時の C++ 機能判定と不成立の診断を表示 |
| `ic list cpp` | 登録された全検査の名前を表示 |
| `ic check cpp -j 4` | 最大 4 プロセスで並列実行し、結果を登録順に表示 |
| `ic check cpp` | 一覧と集計を表示 |
| `ic check cpp --csv` | カレントディレクトリの ic-cpp.csv を上書きし、集計を表示 |
| `ic check cpp --csv=guest.csv --show` | 保存先を指定して一覧も表示 |
| `ic check cpp --filter simd.` | ケース名の部分一致で絞り込み |
| `ic check cpp --timeout 30` | ワーカーの制限を既定の 5 秒から 30 秒に変更 |

各ケースは同じ実行ファイルの子プロセスで実行します。check コマンドの既定は直列で、`--jobs` で 1 ～ 64 の並列度を指定できます。1件ずつ隔離した場合は CSV の elapsed_us にプロセス起動時間を含みます。命令単体の性能測定には使えません。

| 結果 | 意味 |
| --- | --- |
| PASS | 期待値と一致 |
| FAIL | 期待値と不一致、または C++ 例外 |
| CRASH | シグナルなどによる予期しない終了 |
| TIMEOUT | 制限時間を超えたため子プロセスを終了 |
| SKIP | 現在のビルドまたは実行環境で前提条件が成立しない。理由は detail 列に記録 |

終了コードは 0 が成功（SKIP 混在可）、1 が失敗あり、2 が引数・入出力エラー、対象なし、または全件 SKIP です。

## SIMD・浮動小数点・ベクトルレジスタ

```sh
ic coverage simd
ic coverage fp
ic coverage vreg --detail
ic check simd --csv --show -j 4
ic check fp --csv --show -j 4
ic check vreg --csv --show -j 4
ic coverage simd --from ic-simd.csv
```

`ic coverage` は新しく検査を実行します。`--from` を付けると指定した CSV だけを集計します。全スイートの名前は `ic list simd`、`ic list fp`、`ic list vreg` でそれぞれ確認できます。1件ずつ別プロセスで実行して診断を取得する場合は `--batch-size 1` を指定してください。

| スイート | ARM64 | x86_64 |
| --- | --- | --- |
| `simd` | AdvSIMD 318、SVE 系 590 | MMX、SSE、AVX、AVX2、FMA、AVX-512 等の 735 命令名 |
| `fp` | スカラー FP 48 命令名 | x87、スカラー SSE・AVX 系など 213 命令名 |
| `vreg` | 固定長 192 表記、可変長 49 表記 | XMM、YMM、ZMM 各32、K、MM、ST 各8の計120表記 |

[対象と除外範囲](docs/vector-catalog.md)を参照してください。ベクトルの浮動小数点演算は `simd` に含めます。例えば ARM64 では `ic check fp --filter .fadd.` と `ic check simd --group advsimd --filter .fadd.` でスカラーとベクトルを個別に検査できます。x86_64 では `ic check fp --group x87` や `ic check simd --group avx512` で絞り込めます。

[レジスタ検査](cpp/vector_regs.cpp)は、レーンごとに異なる既知値を設定し、固定オペランドの命令を発行してから同じレジスタ群全体を保存し、変更対象外の値も照合します。CI では[生成したアセンブリ](build_vector.rs)の検査ラベル直後に対象レジスタが現れることを逆アセンブルで確認します。

- ARM64 の B/H/S/D/Q/V は同じ32本のレジスタの幅別表記です。ロード時の上位クリア、ストア範囲の前後、レジスタ間転送、同じレジスタを入力と出力にするケースを検査します。Linux では SVE の実行時ベクトル長に合わせて Z0〜Z31、P0〜P15、FFR も検査します。
- x86_64 では SSE の上位保持と VEX・EVEX の上位クリアを分けます。マスクは16/64ビット幅、x87 スタックは80ビットの値で比較します。対応する拡張が一部しか使えない場合は同じレジスタ表記でも PARTIAL になります。
- 命令名の登録率、全ケースの成功率、実行可能な CPU 拡張の範囲は異なります。SKIP は成功に含めません。スカラー命令の全丸めモードや、全レジスタと全オペランドの直積を網羅する検査ではありません。

[QEMU TCG による補足検査](scripts/qemu-arm/README.md)では、Arm の命令語を OS なしのゲストで再実行します。この結果はホストの機能公開や ABI の検証には使わず、ネイティブの集計から分離しています。

## 整数 ISA と汎用レジスタ

```sh
ic coverage isa
ic coverage reg --detail
ic check isa --group arithmetic --csv --show
ic check isa --filter .add. --batch-size 1 --show
ic check reg --group gpr64 --show
```

`coverage` は引数なしで実行すると検査を新しく実行して集計します。既存の実行結果を確認する場合は、以下のように同じ OS・アーキテクチャで取得した CSV を指定します。既定では `isa`、`reg`、`simd`、`fp`、`vreg` は最大64件を1プロセスで実行します。1件ずつ隔離して調べる場合は `--batch-size 1` を指定してください。

```sh
ic check isa -j 4 --csv
ic check reg -j 4 --csv
ic coverage isa --from ic-isa.csv --detail
ic coverage reg --from ic-reg.csv
```

[カタログ v1](docs/isa-catalog.md) は Arm64 の301命令名と x86_64 の180命令名を収録しています。整数演算、論理、シフト、ビット操作、分岐、メモリ、原子命令などが対象です。1行の検査ケースは `isa.arm64.add.x_reg.carry` のように命令、形式、入力条件を区別します。命令名単位の集計はすべてのエンコーディングや入力値の網羅を意味しません。

| 列 | 集計単位は命令名またはレジスタ表記 |
| --- | --- |
| TOTAL | カタログの対象数。OS の ABI で予約されたレジスタは別記 |
| IMPL | 検査を1件以上登録済み |
| RAN | 成功または失敗を1件以上記録 |
| PASS | 登録済みの全条件が成功 |
| SKIP | 全条件が非対応 |
| FAIL | 不一致、異常終了、タイムアウトが1件以上 |
| PARTIAL | 成功と非対応が混在 |
| PASS % | PASS ÷ TOTAL。公開されていない CPU 拡張も分母に残す |

`UNIMPLEMENTED` は検査未登録、`NOT_RUN` は結果が欠けている項目です。重複、未知の検査名、異なる OS やアーキテクチャの CSV は拒否します。絞り込み結果だけでは網羅扱いになりません。CI では基本命令の SKIP、実行失敗、レジスタケースの欠落を許容しません。

### レジスタ検査の仕組み

[生成コード](build_reg.rs) がオペランドを固定したアセンブリを組み立て、[検査側](cpp/registers.cpp) が2種類の初期パターンで宛先、変更対象外の汎用レジスタ、条件フラグを照合します。CI は各対象ラベルの直後の命令とレジスタ名を逆アセンブルして確認します。

- AArch64 は X0〜X30、W0〜W30、SP、WSP、XZR、WZR の66表記です。[Apple の ABI](https://developer.apple.com/documentation/xcode/writing-arm64-code-for-apple-platforms) に従い macOS では X18/W18 を `ABI_RESERVED` とし、X29 は有効なフレームを維持します。
- x86_64 は16本の64・32・16・8ビット表記と AH、BH、CH、DH の計68表記です。32ビット書き込みの上位クリア、8・16ビット書き込みの他ビット保持を確認します。
- 同じ物理レジスタの幅別表記を区別します。スタックポインタには任意の値を書き込まず、安全な範囲の位置調整または読み出しで検査します。各命令と全レジスタの直積を実行するものではありません。

### x86_64 命令変換の比較

`ic check isa --filter .cmpxchg. --batch-size 1 --show` で、比較不一致時の算術フラグとメモリ、アキュムレータを確認できます。[独立した確認プログラム](scripts/cmpxchg_control.cpp) は CMP の両方向と CMPXCHG、LOCK CMPXCHG のフラグを比較します。x86_64 向けにビルドしてください。macOS arm64 上で Rosetta と比較する場合はコンパイル時に `-arch x86_64` を指定します。

```sh
c++ -std=c++20 -O0 scripts/cmpxchg_control.cpp -o /tmp/ic-cmpxchg
/tmp/ic-cmpxchg
```

## C++20 とプラットフォームの検査範囲

- 固定幅整数（int8_t ～ uint64_t）、基本整数型、文字型、size_t、ptrdiff_t、intptr_t、uintptr_t、浮動小数点型、bool。型に応じて四則演算、剰余、比較、変換、ビット演算、シフト、上位ビットを使う演算、NaN・無限大・負のゼロ、論理演算を検査します。小さい整数型には C++ の整数昇格が適用されます。
- `ic check cpp --filter types.int64_t.` で int64_t の演算だけを実行できます。
- C++20 の概念、コルーチン、三方比較、定数評価、例外、仮想関数など
- 標準ライブラリのコンテナ、アルゴリズム、ranges、数値、文字列、入出力、時刻、メモリ、並行処理など
- Arm64 は NEON と DotProd、x86_64 は SSE2、AVX、AVX2、FMA、AVX-512F。実行環境が公開する機能を調べ、利用可能な拡張で演算結果を検証します。各アーキテクチャに対応するケースだけが一覧に出ます。

### ユーザー空間の CPU・OS 検査

| フィルター | 主な対象 |
| --- | --- |
| `cpu.x86.tsc.` | Linux での CPUID、TSC 周波数、RDTSC と RDTSCP の CPU 移動前後の単調性 |
| `cpu.x86.` | BMI1、BMI2、LZCNT、POPCNT、MOVBE、CRC32C、フェンス |
| `cpu.arm64.atomic.` | 排他アクセスと LSE、4 スレッド競合時の旧値と最終値 |
| `cpu.arm64.flags.` | ADDS・SUBS・ANDS 後の条件選択、分岐、ADC・SBC、NZCV |
| `cpu.arm64.fp.` | FPCR の丸めモード、整数変換、FPSR の累積と復元 |
| `simd.neon.` | LD2/3/4・ST2/3/4 のレーン順、非整列、ページ境界、ポストインデックス |
| `simd.` | 上記に加え、環境に応じて DotProd、FP16、SVE、SSE、AVX、AVX-512 など |
| `os.` | 時計、ページのマッピングと保護、シグナル、pthread、パイプ、ローカルソケット、epoll・kqueue など |

例として `ic check cpp --filter cpu.arm64.atomic. --csv=atomic.csv --show` で該当行だけを検査できます。CPU、SIMD、OS の検査はバッチ指定時も個別プロセスで実行します。TSC はワーカーの許可済み CPU から最大8個を選び、先頭に戻るまで1巡します。単一 CPU や移動が許可されない環境では移動ケースだけが SKIP になります。周波数は CPUID leaf 0x15 の3値が揃ったときだけ算出します。CPU 機能を公開しているのに命令実行でシグナルを受けた場合は CRASH です。

`ic probes cpp` はバイナリをビルドした環境の検出結果です。ヘッダーが存在しても宣言やリンクに必要なシンボルが欠けている場合があります。実行ポリシー付きアルゴリズムや特殊関数のオーバーロードは別途 C++ の requires 式で確認します。CPU 拡張や OS の制約は実行先で判定します。

## 網羅性の確認方法

[C++20 作業草案 N4861](https://github.com/cplusplus/draft/tree/n4861/source) の [headers] にある C++ ヘッダー 77 件と C 由来の 21 件を [headers.inc](cpp/library/headers.inc) に列挙しています。ヘッダーの有無、API がコンパイル可能か、実行時の検査に成功したかは別の情報です。

- [演算子検査表](docs/operators.md) に型、演算子分類、検査条件と集計方法をまとめています。例として `types.int64_t.add.normal`、`types.int64_t.add.upper_boundary`、`types.int64_t.add_assign.normal` を個別に出力します。
- [コンテナ・文字列・正規表現・入出力の検査表](docs/containers.md) に追加したオーバーロードと残る制約をまとめています。
- [アルゴリズム・数値・時刻の検査表](docs/algorithms.md) に宣言名との照合と環境差をまとめています。
- `compile_time` の検査は型特性や概念などコンパイル時に決まる値を確認します。C++ は release でも -O0 でコンパイルしますが、定数評価が行われる場合があります。
- `std.process.` の検査は終了関数やシグナル処理で子プロセスが所定の経路を通ることを確認します。ファイル変更を伴う検査では専用の一時ディレクトリか一時ファイルを使います。

全件実行は登録済みケースを対象とします。テンプレートの全型、全オーバーロード、全入力の組み合わせを網羅したという意味ではありません。たとえばコンテナでの任意のアロケーターや比較器、ロケール別の結果、ユーザー定義演算子の全組み合わせは対象外です。未定義動作に対する特定の結果は期待しません。処理系が提供しない機能や非対応の CPU 拡張は SKIP に含まれます。

## 開発と CI

Rust の [main.rs](src/main.rs) から C ABI で [registry.cpp](cpp/registry.cpp) を呼び出し、各検査を番号で実行します。演算子は [scalars.hpp](cpp/scalars.hpp)、標準ライブラリは [algorithms](cpp/algorithms)、[containers](cpp/containers)、[library](cpp/library)、基本検査は [suite.cpp](cpp/suite.cpp) にあります。C++ 例外は ABI 境界で捕捉します。

```sh
cargo test --release --locked
ic list cpp > cases.txt
ic check cpp --csv --jobs 4 --batch-size 64
python3 scripts/report.py cases.txt ic-cpp.csv > report.md
```

`--batch-size 64` を付けると、演算子、コンテナなどの連続した検査を最大 64 件ずつ同じ子プロセスで実行できます。複数件をまとめた場合の elapsed_us は各検査の実行時間のみで、短い検査では 0 になることがあります。タイムアウトはワーカー単位です。各結果を逐次パイプに書き出し、異常終了時は完了済みの結果を保持し、途切れた検査の次から新しいワーカーで再開します。標準ストリーム、終了処理、グローバル設定などに関わる検査は個別に実行します。

GitHub Actions は `--jobs 4 --batch-size 64` を指定し、macOS arm64、Ubuntu arm64、Ubuntu x86_64 で実行します。登録名と CSV の行数、順序、一意性を確認し、ジョブのサマリーに分類別集計と gzip 圧縮した CSV を掲載します。Full CSV のコードブロックを `results.b64` に保存した場合は次の方法で展開できます。

```sh
python3 -c 'import base64,gzip,pathlib; p=pathlib.Path; p("results.csv").write_bytes(gzip.decompress(base64.b64decode(p("results.b64").read_bytes())))'
```


### Ubuntu での標準ライブラリの差異

Ubuntu 24.04 の GCC 13 環境では、文字列5型で `compare(4, 1, string_view)` が長さ3の文字列に対して範囲外例外を捕捉できず終了します。また、同一キーへのヒント付きノード挿入時に `unordered_map` と `unordered_set` で元のノードが空になります。期待値は [N4861 の文字列比較](https://github.com/cplusplus/draft/blob/n4861/source/strings.tex#L3052-L3073) と [順序なしコンテナの要件](https://github.com/cplusplus/draft/blob/n4861/source/containers.tex#L2705-L2718) に従っています。

CLI はこの7件を CRASH または FAIL として記録し、終了コード 1 を返します。通常の `scripts/report.py` も失敗を返します。CI では `--compare-native` を指定し、同じ環境で [独立した C++ プログラム](scripts/library_control.cpp) をビルドして再現性を検証します。独立プログラムでも同じ不一致が再現された場合のみ警告とし、元の判定と件数を保持します。別のケースの失敗や異なる終了理由は CI の失敗です。したがって CI の成功だけで全検査成功とは判断できません。各ジョブの集計と CSV で確認してください。
