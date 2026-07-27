---
description: C単体テストを実行し、カバレッジ90%を目標に自動でテストを増やしていく
agent: build
---

# 単体テスト実行（カバレッジ駆動）

このプロジェクトは C99 リングバッファライブラリで、`ring_buffer.c` に対する単体試験を `test_ring_buffer.c` に書く。ビルドツールは `gcc` + `gcov`、カバレッジ集計は `lcov` を想定する（無ければ `gcov` の raw 出力で代替）。

## 目標

- **行カバレッジ 90% 以上**
- 未達なら **未カバー箇所を分析 → テスト追加 → 再測定** を自動で繰り返す
- 全結果を `tests/results/` に Markdown で保存
- カバレッジHTMLレポートを `tests/coverage/` に保存

## 実行方針

引数 `$ARGUMENTS` で挙動を切り替える:

- **引数なし** → 全テスト実行＋カバレッジ計測＋90%未達なら追加ラウンドまで
- **`--once`** → 1回だけ実行して結果保存（追加ラウンドはしない）
- **`--target=N`** → カバレッジ目標を N% に上書き（例: `--target=95`）
- **`--max-rounds=N`** → 追加ラウンドの上限（デフォルト5）

## 手順

### Phase 1. ビルド＆1回目のテスト

1. **カバレッジ付きでビルド**
   ```bash
   mkdir -p build
   gcc -O0 -g --coverage -Wall -Wextra \
       -o build/test_ring_buffer \
       ring_buffer.c test_ring_buffer.c
   ```
   （`--coverage` は `-fprofile-arcs -ftest-coverage` の別名。実行時に `.gcda` を吐く）

2. **テスト実行**
   ```bash
   ./build/test_ring_buffer
   ```
   pass/fail/skip を集計。失敗があれば止めずに全部走らせて結果を集める。

3. **カバレッジ計測**
   ```bash
   # 生の gcov 情報
   gcov -o build ring_buffer.c

   # lcov があるなら HTML 化
   lcov --capture --directory build --output-file build/coverage.info \
        --rc lcov_branch_coverage=1
   lcov --remove build/coverage.info '*/test_*' --output-file build/coverage.filtered.info
   genhtml build/coverage.filtered.info --output-directory tests/coverage
   ```
   - `lcov`/`genhtml` が無い場合は `gcov` の `.gcov` ファイルをそのまま `tests/coverage/raw/` に保存
   - 行カバレッジ・関数カバレッジ・分岐カバレッジの3値を抽出

### Phase 2. 目標未達なら追加ラウンド

4. **カバレッジが目標未満なら**:
    - `ring_buffer.c` の **未カバー行**（`.gcov` の `#####` 行）を洗い出す
    - どの API のどの分岐が未達か特定（例: `rb_pop` の NULL チェック、`rb_push` の満杯分岐など）
    - 仕様書 `01_ring_buffer_spec.md` の「§8 単体試験観点」を再確認し、まだ書いていないケースを `test_ring_buffer.c` に追加
    - Phase 1 に戻る（ラウンド数を +1、`--max-rounds` を超えたら中断）

5. **目標達成 or ラウンド上限で終了**したら次へ

### Phase 3. 結果を保存

6. **結果Markdownを保存**（`tests/results/YYYY-MM-DD_HH-MM_unit.md`）:
   - 日時は `!\`date "+%Y-%m-%d_%H-%M"\`` で取得
   - `tests/results/` が無ければ作る
   - 内容:
     - 実行日時 / コマンド / 引数
     - ラウンドごとの pass・fail・skip 集計
     - **各ラウンドの行/関数/分岐カバレッジ推移表**
     - 失敗テストの詳細（テスト名・失敗理由・原因の当たり）
     - 追加したテストケース一覧（何を狙って追加したか）
     - 最終カバレッジと目標達成可否
     - 未カバーのまま残った行と、その理由

7. **カバレッジレポートの保存先**
   - HTML版: `tests/coverage/index.html`（`lcov` 使えた場合）
   - Raw版: `tests/coverage/raw/*.gcov`（フォールバック）
   - 過去分は `tests/coverage/archive/YYYY-MM-DD_HH-MM/` に退避

8. **保存後、Markdownとカバレッジのパスをユーザーに報告**

## 制約

- `ring_buffer.c` / `ring_buffer.h` **本体は改変禁止**。テストを増やすのみ
    - 例外: 仕様書と実装が明確に矛盾している場合のみ、ユーザーに指摘して合意を取ってから修正
- 新規テストは必ず `test_ring_buffer.c` に追加（別ファイルは作らない）
- カバレッジ 100% を目指して過剰なモック・意味のないテストを書かない
    - 未カバーの理由が「到達不能コード」「防御的コード」なら理由を明記して残す

## 参考

- 対象ソース: `ring_buffer.c` / `ring_buffer.h`
- テストファイル: `test_ring_buffer.c`
- 仕様書: `01_ring_buffer_spec.md`（§8 単体試験観点を優先）
- カバレッジツール: `gcov` / `lcov` / `genhtml`
- 出力先:
    - テスト結果MD → `tests/results/`
    - カバレッジHTML → `tests/coverage/`

引数: $ARGUMENTS
