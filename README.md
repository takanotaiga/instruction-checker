# instruction-checker (ic)

Hypervisor や JIT 上のユーザー空間で、C++20 のコードが期待値どおりに動くかを調べる Rust CLI です。同じバイナリをホストとゲストの両方で実行し、ケース名ごとに結果を比較できます。

## 実行

Rust stable（Edition 2024 対応）、Cargo、C++20 対応のコンパイラと標準ライブラリを使用します。macOS は Xcode Command Line Tools、Ubuntu 24.04 は g++ を想定しています。

```sh
cargo install --path . --locked
ic check cpp --csv --show
```

インストールせずに試す場合は `cargo run --release -- check cpp --csv --show` で実行できます。

| コマンド | 動作 |
| --- | --- |
| `ic check cpp` | 一覧と集計を表示 |
| `ic check cpp --csv` | カレントディレクトリの ic-cpp.csv を上書きし、集計を表示 |
| `ic check cpp --csv=guest.csv --show` | 保存先を指定して一覧も表示 |
| `ic check cpp --filter simd.` | ケース名の部分一致で絞り込み |
| `ic check cpp --timeout 30` | 1 件の制限を既定の 5 秒から 30 秒に変更 |

各ケースは同じ実行ファイルの子プロセスで順番に実行します。CSV の elapsed_us はプロセス起動を含む経過時間です。命令単体の性能測定には使えません。

| 結果 | 意味 |
| --- | --- |
| PASS | 期待値と一致 |
| FAIL | 期待値と不一致、または C++ 例外 |
| CRASH | シグナルなどによる予期しない終了 |
| TIMEOUT | 制限時間を超えたため子プロセスを終了 |
| SKIP | 標準ライブラリ機能または CPU 拡張が利用不可 |

終了コードは 0 が成功（SKIP 混在可）、1 が失敗あり、2 が引数・入出力エラー、対象なし、または全件 SKIP です。

## 検査範囲

- 固定幅整数（int8_t ～ uint64_t）、基本整数型、文字型、size_t、ptrdiff_t、intptr_t、uintptr_t、浮動小数点型、bool。型に応じて四則演算、剰余、比較、変換、ビット演算、シフト、上位ビットを使う演算、NaN・無限大・負のゼロ、論理演算を検査します。小さい整数型には C++ の整数昇格が適用されます。
- `ic check cpp --filter types.int64_t.` で int64_t の演算だけを実行できます。
- C++20 の概念、コルーチン、三方比較、定数評価、例外、仮想関数など
- 標準ライブラリのコンテナ、アルゴリズム、ranges、数値、文字列、入出力、時刻、メモリ、並行処理など
- Arm64 は NEON と DotProd、x86_64 は SSE2、AVX、AVX2、FMA、AVX-512F。実行環境が公開する機能を調べ、利用可能な拡張で演算結果を検証します。各アーキテクチャに対応するケースだけが一覧に出ます。

登録済みの具体例を全件実行します。標準の全関数・全オーバーロードや全 CPU 命令の網羅性は保証しません。コンパイル時の機能はビルド環境で検査されます。C++ は最適化を抑えるため release でも -O0 を使用しますが、定数畳み込みは起こり得ます。

## 開発

Rust の src/main.rs が言語ごとのレジストリと実行関数を呼び出します。C++ の登録先は cpp/suite.cpp、SIMD の検出・演算は cpp/simd.hpp と cpp/simd.inc にあります。C++ の例外は C ABI を越える前に捕捉します。

`cargo test --locked` で CLI を検証できます。GitHub Actions は macOS arm64、Ubuntu arm64、Ubuntu x86_64 の各ネイティブ環境で全件を実行し、環境別の CSV を ジョブのサマリーに掲載します。
