---
description: 結合テストを vitest で実行する。引数でファイル・パターンを絞れる。
agent: build
---

# 結合テスト実行

このプロジェクトの結合テストは `tests/integration/` 配下に配置されており、vitest で実行する。

複数モジュール（`src/stores/` × `src/lib/` の駒移動ロジック、`src/components/` × `src/stores/` の状態連携など）をまたいだ振る舞いを検証する層。

## 実行方針

引数 `$ARGUMENTS` の内容で挙動を分岐する：

- **引数なし** → `tests/integration/` 配下の全ての結合テストを実行
- **ファイル名 / パターン指定あり** → そのパターンに一致するテストのみ実行
- **`--watch` が含まれる** → watch モードで起動
- **`--coverage` が含まれる** → カバレッジ計測を有効化して実行

## 手順

1. `package.json` の `scripts.test` に vitest が定義されていることを確認
2. 以下のいずれかを実行:
   - 全実行: `npx vitest run tests/integration`
   - パターン指定: `npx vitest run tests/integration -t "<pattern>"` または `npx vitest run <path>`
   - watch: `npx vitest tests/integration`
   - coverage: `npx vitest run tests/integration --coverage`
3. 実行結果を確認し、失敗テストがあれば：
   - どのテストが落ちたか（ファイル・テスト名）
   - 失敗理由（assertion mismatch / runtime error / timeout など）
   - **どのモジュール間の連携で壊れたか**（stores↔lib、components↔stores など）を切り分ける
   - 該当する `src/` のコードを読んで原因の当たりをつける
   を報告する
4. 成功時は pass 数・duration・カバレッジ（該当時）を簡潔に報告
5. **実行結果を必ず `tests/results/` に Markdown で保存する**：
   - ファイル名: `YYYY-MM-DD_HH-MM_integration[_<pattern>].md`（例: `2026-07-23_17-02_integration.md`、パターン指定時は `2026-07-23_17-02_integration_board.md`）
   - 日時は `!\`date "+%Y-%m-%d_%H-%M"\`` で取得
   - 内容: 実行日時 / コマンド / 引数 / pass・fail・skip 集計 / 失敗テストの詳細（ファイル・テスト名・失敗理由） / モジュール間連携の切り分け結果 / 原因の当たり / duration / カバレッジ
   - watch モード時は保存不要（都度変わるため）
   - 保存後、保存先パスをユーザーに報告する

## 制約

- ソースコード（`src/`）は勝手に修正しない。原因の指摘と修正案の提示までに留める
- 新規テストを追加する場合は必ず `tests/integration/` 配下に置く
- 単体テストで検証すべき単一モジュール完結のケースは `tests/unit/` へ、E2E は `tests/e2e/` へ回す
- `tests/unit/` `tests/e2e/` のファイルは対象外

## 単体テストとの切り分け

| | 単体テスト (`tests/unit/`) | 結合テスト (`tests/integration/`) |
|---|---|---|
| スコープ | 1関数・1モジュール完結 | 複数モジュールの連携 |
| 依存 | モックで潰す | 実物同士を組み合わせる |
| 例 | `isLegalMove()` の判定 | 「駒移動 → store 更新 → 王手判定」の一連 |

## 参考

- 実行対象パス: `tests/integration/`
- 対象ソース: `src/app/`, `src/components/`, `src/lib/`, `src/stores/`（複数を横断）
- テストランナー: vitest（`package.json` 参照）

引数: $ARGUMENTS
