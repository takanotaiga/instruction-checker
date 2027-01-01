# instruction-checker (ic)

Hypervisor や JIT 上のユーザー空間で、C++20 のコードが期待値どおりに動くかを調べる Rust CLI です。同じバイナリをホストとゲストの両方で実行し、ケース名ごとに結果を比較できます。

## 実行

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

各ケースは同じ実行ファイルの子プロセスで実行します。既定は直列で、`--jobs` で 1 ～ 64 の並列度を指定できます。既定では CSV の elapsed_us にプロセス起動時間を含みます。命令単体の性能測定には使えません。

| 結果 | 意味 |
| --- | --- |
| PASS | 期待値と一致 |
| FAIL | 期待値と不一致、または C++ 例外 |
| CRASH | シグナルなどによる予期しない終了 |
| TIMEOUT | 制限時間を超えたため子プロセスを終了 |
| SKIP | 現在のビルドまたは実行環境で前提条件が成立しない。理由は detail 列に記録 |

終了コードは 0 が成功（SKIP 混在可）、1 が失敗あり、2 が引数・入出力エラー、対象なし、または全件 SKIP です。

## 検査範囲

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
