# C++20 組み込み演算子の検査表

[公開草案 N4861 の第7章](https://timsong-cpp.github.io/cppwp/n4861/expr)に沿い、[scalars.hpp](../cpp/scalars.hpp) にある `types.` の検査を分類した。第7.6節の各演算子分類と第7.3節の各標準変換分類に対応する例を登録している。型・演算子・入力条件の全組み合わせ、ユーザー定義のオーバーロード、規格の各段落の適合性までを保証するものではない。

## 型と件数

同じ実体を指す型別名も別の名前で記録する。例えば `int64_t` と `long` が同じ型なら、2件の成功が異なる命令の実行を意味するとは限らない。1件には主対象の演算、入力値の準備、戻り値や副作用の検証が含まれる。

| 検査群 | 型と条件 | 件数 |
| --- | --- | ---: |
| `common` | 全49型。代入、比較、論理と短絡、条件演算子、カンマ、キャスト、型情報等 | 49 × 45 |
| `conversions` | 全49型名から全49型名への明示的変換。正の値を使用 | 49 × 49 |
| `pointers` | 全49型へのポインタ。配列内の演算、比較、要素参照、割り当て等 | 49 × 34 |
| `numeric` | bool 以外の48型。四則演算、複合代入、前置・後置、極値比較等 | 48 × 23 |
| `signed_values` | 符号付き整数と浮動小数点。負数の演算 | (S + 3) × 10 |
| `integral` | bool 以外の整数45型。剰余、ビット、シフト、上位ビット等 | 45 × 32 |
| `signed_integral` | 負数の剰余、符号拡張、符号ビット等 | S × 12 |
| `unsigned_integral` | 最大値・ゼロをまたぐ演算等 | (45 − S) × 13 |
| `floating` | float、double、long double。小数、丸め、非正規化数、負のゼロ、無限大、NaN | 3 × 27 |
| `boolean` | bool の整数昇格と代入時の変換 | 22 |
| 混合型の共通検査 | 異なる型名の順序付き組。算術、比較、論理、代入、条件、カンマ | 49 × 48 × 19 |
| 混合整数の追加検査 | 剰余、ビット、シフトとその複合代入 | 46 × 45 × 12 |
| 混合整数の負数検査 | 左辺に負数、右辺に bool 以外の符号なし整数 | N × 8 |
| 混合型の三方比較 | `a <=> b` が型検査を通る順序付き組 | W |
| `other` | 標準変換、メンバポインタ、列挙型、動的キャスト、例外、コルーチン等 | 60 |

S は整数45型のうち `std::is_signed_v<T>` が真の型名数。N は負数検査の組数、W は三方比較可能な組数。合計は **79,122 + 9 × S + 8 × N + W** 件。char と wchar_t の符号は実装に依存する。

- 基本算術19型は bool、char、signed char、unsigned char、wchar_t、char8_t、char16_t、char32_t、short、int、long、long long と各 unsigned 版、float、double、long double。
- 残る30型は 8/16/32/64 ビットの固定幅・least・fast の各符号あり／なし、intmax_t、uintmax_t、size_t、ptrdiff_t、intptr_t、uintptr_t。

## 混合型の組み合わせ

[types.inc](../cpp/scalar/types.inc) にある49型名の異なる順序付きペアを全2,352通り検査する。同名同士は単独型の表で検査する。例えば `types.int64_t.uint32_t.add.normal` と `types.uint32_t.int64_t.add.normal` は個別の結果になる。least、fast、最大幅、サイズ、ポインタ関連の型別名も含む。同じ基本型を指す別名では同じテンプレートの実体を共有する。

- [pairs.inc](../cpp/scalar/pairs.inc) が型の組ごとに演算子を選ぶ。浮動小数点を含む剰余・ビット・シフト演算や、暗黙の縮小変換などで不適格となる三方比較は登録しない。C++20 で有効な比較式がコンパイラ側の不備で拒否される場合まで検出する仕組みではない。
- 通常の算術演算には主に6と2、bool には true を使う。演算結果と型を比較し、複合代入では返された参照と代入後の値も確認する。負数の追加検査は符号付き左辺の −1 と符号なし右辺の2または最大値を使う。全組の値域・丸め境界・例外状態を列挙したものではない。

## 規格の節と検査名

表中の名前は `types.` に続く部分の例。`T` は入力型名に置き換える。

| N4861 | 演算または条件 | 検査名の例 |
| --- | --- | --- |
| 7.3.1–7.3.14 | 左辺値、配列、関数、実体化、修飾、昇格、算術、各種ポインタ、真偽値への変換 | `core.conversion.lvalue_to_rvalue` など14件 |
| 7.4 | 通常の算術型変換 | `int32_t.uint32_t.less.negative_vs_unsigned` |
| 7.5 | ラムダ、畳み込み、要求式 | `core.lambda.capture`, `core.fold.left`, `core.requires.compound` |
| 7.6.1.1–7.6.1.5 | 添字、呼び出し、関数形式のキャスト、メンバ参照、後置増減 | `T.pointer.subscript.reversed`, `core.call.function_pointer`, `T.functional_cast.one`, `core.arrow.field`, `int.post_increment.normal` |
| 7.6.1.6–7.6.1.10 | dynamic_cast、typeid、static_cast、reinterpret_cast、const_cast | `core.dynamic_cast.reference`, `core.typeid.polymorphic`, `T.static_cast.int.positive`, `T.pointer.reinterpret_cast.roundtrip`, `T.pointer.const_cast.write` |
| 7.6.2.1–7.6.2.2 | 単項の正負、否定、補数、アドレス、間接参照、前置増減 | `int.unary_minus.negative`, `uint8_t.bit_not.zero`, `T.pointer.dereference.write`, `int.pre_decrement.normal` |
| 7.6.2.3–7.6.2.6 | co_await、sizeof と可変長引数、alignof、noexcept | `core.co_await.ready`, `T.sizeof.unevaluated`, `core.sizeof_pack.empty`, `T.alignof.address`, `core.noexcept.may_throw` |
| 7.6.2.7–7.6.2.8 | new、new[]、delete、delete[] | `core.new.placement`, `core.new_array.empty`, `core.delete.destructor`, `core.delete_array.destructor` |
| 7.6.3–7.6.4 | C形式のキャスト、メンバポインタ | `T.c_style_cast.one`, `core.dot_star.field`, `core.arrow_star.member_function` |
| 7.6.5–7.6.7 | 乗除、剰余、加減算、シフト | `int.mod.negative_dividend`, `uint64_t.add.wrap`, `int64_t.shift_right.sign_extend` |
| 7.6.8–7.6.10 | 三方、関係、等価比較 | `double.spaceship.nan`, `T.less.equal`, `T.not_equal.different` |
| 7.6.11–7.6.13 | ビット積、排他的論理和、ビット和 | `int.bit_and.normal`, `int.bit_xor.high_bits`, `int.bit_or.normal` |
| 7.6.14–7.6.16 | 論理積、論理和、条件演算子 | `T.logical_and.short_circuit`, `T.logical_or.evaluate_rhs`, `T.conditional.skip_true` |
| 7.6.17–7.6.18 | co_yield、throw | `core.co_yield.value`, `core.throw.rethrow` |
| 7.6.19–7.6.20 | 代入、全10種の複合代入、カンマ | `T.assign.zero`, `int64_t.uint32_t.shift_left_assign.normal`, `T.comma.sequence` |

## 再確認

```sh
ic list cpp | grep '^types\.' > operators.txt
ic check cpp --jobs 4 --batch-size 64 --filter types. --csv=operators.csv
python3 - <<'PY'
import csv
from pathlib import Path
names = Path("operators.txt").read_text().splitlines()
assert len(names) == len(set(names))
signed = sum(n.endswith(".shift_right.sign_extend") for n in names)
from itertools import permutations, product
import re
entries = re.findall(r"^IC_(\w+)\((\w+), [^,]+, (\w+)\)$",
                     Path("cpp/scalar/types.inc").read_text(), re.M)
all_types = {name for _, _, name in entries}
mixed = all_types
integers = {name for _, kind, name in entries if name in mixed and kind != "FLOAT"}
assert (len(all_types), len(mixed), len(integers)) == (49, 49, 46)
casts = {f"types.{a}.static_cast.{b}.positive" for a,b in product(all_types, repeat=2)}
assert casts <= set(names)
pairs = {(a,b) for n in names for _,a,b,*_ in [n.split(".")] if b in mixed}
assert pairs == set(permutations(mixed, 2))
negative = sum(n.endswith(".less.negative_vs_unsigned") for n in names)
three_way = sum(n.endswith(".spaceship.less") and n.split(".")[2] in mixed for n in names)
assert len(names) == 79122 + 9 * signed + 8 * negative + three_way
assert sum(n.startswith("types.core.conversion.") for n in names) == 14
with open("operators.csv") as f:
    rows = [r for r in csv.DictReader(f) if r["case"].startswith("types.")]
assert sorted(r["case"] for r in rows) == sorted(names)
assert all(r["status"] == "PASS" for r in rows)
PY
```

未定義動作になる符号付きオーバーフロー、ゼロでの整数除算、昇格後のビット幅以上のシフト、不正な参照は入力に含めない。狭い整数は昇格した後に演算される。sizeof、noexcept、requires 等の性質は主にコンパイル時に検査される。各演算に対応する機械語命令の発行は別途確認が必要。
