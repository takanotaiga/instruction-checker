# QEMU TCG による Arm ベクトル命令の補足検査

Arm64 Mac 上で Python 3.10 以降、Clang・Clang++（C++20、AArch64 ELF アセンブラ対応）、`qemu-system-aarch64` を用意する。リポジトリのルートから実行する。

```sh
python3 scripts/qemu-arm/check.py
```

QEMU が PATH にないときは `QEMU=/絶対パス/qemu-system-aarch64` を指定する。検証環境は Apple Clang 21 と QEMU 11.2.0。生成物は一時ディレクトリに置き、終了時に破棄する。ゲストは結果の表示と終了に semihosting を使うため、信頼できるチェックアウトでだけ実行する。

`fixtures.cpp` が既存の入力と期待値を取り出し、`check.py` が検査対象の命令語と比較処理を `start.s` に組み込む。QEMU の virt マシン上で OS なしの EL1 ゲストを起動し、次の各群を実行する。

- `vector_arm` の AdvSIMD・スカラ浮動小数点を1回。レジスタとメモリ、NZCV、FPSR の値を照合する。
- `vector_sve`、`vector_sve2`、`vector_svefp`、`vector_svemem`、`vector_sveextra` を 128・256・512・2,048 ビットの各ベクトル長で実行する。反復ロードのブロックがベクトル長を超えるケースは対象外。メモリ入力を 4 KiB 境界に置き、最初のフォールトで終了するロードなどでページをまたがないようにする。

未知の命令による例外は SKIP。値の不一致、全件スキップ、予期しない例外、ベクトル長の不一致はエラーになる。ホストの機能判定、Linux ユーザー空間の ABI、全レジスタの組み合わせは対象外。ネイティブ CI とは別に結果を扱う。
