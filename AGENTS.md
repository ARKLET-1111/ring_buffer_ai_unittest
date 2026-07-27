# AGENTS.md

このリポジトリで作業する **すべてのAIエージェント**（OpenCode / Claude Code / Cursor / Nemotron-3-Super 等、モデル問わず）が守るべき前提・ルールをまとめる。人間の共同編集者にも同じルールが適用される。

「困ったら AGENTS.md を見る」で判断できることを目指す。ここに書かれていない事案は仕様書（`01_ring_buffer_spec.md`）を最優先し、それでも決まらなければ利用者に確認する。

---

## 1. プロジェクト概要

- **目的**: ローカルLLM（Nemotron-3-Super 等）にC言語で「リングバッファライブラリ」を自動実装させ、単体試験生成・カバレッジ計測・コード解析まで一気通貫で回すサンプル
- **対象言語**: C99
- **想定用途**: 組込み系（シリアル通信受信バッファ、センサーデータバッファ）
- **仕様書**: [`01_ring_buffer_spec.md`](./01_ring_buffer_spec.md) が **単一の真実**（Single Source of Truth）
- **成果物のライセンス**: 未定（明示指示があるまで LICENSE ファイルは作らない）

---

## 2. リポジトリのディレクトリ規約

```
ring_buffer_ai_unittest/
├── AGENTS.md                    … 本ファイル（ルール集）
├── README.md                    … 人間向け説明
├── 01_ring_buffer_spec.md       … 仕様書（変更禁止／要変更なら利用者確認）
├── ring_buffer.h                … 公開ヘッダ（仕様書と1:1）
├── ring_buffer.c                … 実装本体
├── test_ring_buffer.c           … 単体試験コード
├── Makefile                     … ビルド・テスト・カバレッジ用
├── build/                       … ビルド生成物（Git管理外）
├── tests/
│   ├── results/                 … 単体テスト実行結果Markdown（自動生成）
│   └── coverage/                … カバレッジHTMLレポート（自動生成）
│       ├── index.html
│       ├── raw/                 … `.gcov` 生ファイル
│       └── archive/YYYY-MM-DD_HH-MM/  … 過去分退避
├── analysis/                    … Serena MCP解析レポート（自動生成）
├── .opencode/                   … OpenCode スラッシュコマンド定義
│   ├── README.md
│   ├── commands/
│   │   ├── unit-test.md
│   │   ├── integration-test.md
│   │   └── serena-analyze.md
│   └── agents/
├── .serena/                     … Serena プロジェクト設定
└── .git/
```

### ファイル配置ルール

- **ソースコード**（`.c` / `.h`）は原則プロジェクトルート直下（このライブラリは小規模のため階層を作らない）
- **テストコードは `test_ring_buffer.c` の1ファイルに集約**。カテゴリ別に分割しない
- **自動生成物は `build/` / `tests/` / `analysis/` 配下**に限定。ルート直下に散らかさない
- 一時ファイル・スクラッチは `~/Downloads/tmp/ring_buffer_ai_unittest/` に逃がす（リポジトリ内に置かない）

---

## 3. Cコーディング規約

### 3.1 言語標準・コンパイラフラグ

- **C99 準拠**（`gcc -std=c99` / `clang -std=c99` でwarning無しに通ること）
- 依存ヘッダは `<stddef.h>` `<stdint.h>` `<stdbool.h>` のみ（仕様書 §1）
- コンパイル時のwarningフラグ:
    ```bash
    -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Werror
    ```
    warning もエラー扱い。抑制する場合は `#pragma GCC diagnostic` で局所化＋理由をコメント

### 3.2 命名規約

| 対象 | 規約 | 例 |
|---|---|---|
| 関数名 | `rb_` プレフィックス + snake_case | `rb_push`, `rb_free_space` |
| 型名 | `_t` サフィックス + snake_case | `ring_buffer_t` |
| 構造体メンバ | snake_case・省略しない | `capacity`, `count` |
| マクロ・定数 | UPPER_SNAKE_CASE | `RB_OK`, `RB_ERR_NULL` |
| ローカル変数 | 短い snake_case（`i`, `data`, `count_old` 等） | |
| 静的変数・内部関数 | `static` を必ず付ける | `static bool is_full_locked(...)` |

- **1文字変数はループ変数（`i` `j` `k`）とポインタの慣用（`p`）以外禁止**
- 略語は業界標準のみ許可（`rb`, `buf`, `len`, `cap` は OK）

### 3.3 コードスタイル

- インデント: **スペース4文字**（タブ禁止）
- 1行の長さ: **100文字以内**
- ブレース: **K&Rスタイル**
    ```c
    if (cond) {
        do_something();
    } else {
        do_other();
    }
    ```
- 1文の `if` でもブレース必須（`if (x) return -1;` は禁止 → `if (x) { return -1; }`）
- ポインタの `*` は変数側に付ける: `uint8_t *buffer`（NOT `uint8_t* buffer`）
- `const` は型の右側: `const ring_buffer_t *rb`

### 3.4 エラー処理・戻り値

- 戻り値は仕様書 §5 に従う（`0` = 成功、`-1` = 失敗、状態問い合わせ関数は仕様書 §4.6 の表）
- `errno` は使わない
- `assert` / `abort` / `exit` は禁止（組込み想定のため）
- 動的メモリ確保・解放（`malloc` / `free` / `calloc` / `realloc`）は **一切使用禁止**
- 標準出力・ログ出力（`printf` / `fprintf`）はライブラリ本体（`ring_buffer.c`）では禁止（テストコードでは可）

### 3.5 コメント

- **1関数につき Doxygen 風の関数コメントを1つ**（`/** ... */`）
    - `@brief` / `@param` / `@return` / `@note`（必要時）
- 関数内コメントは **WHY を書く**（WHAT は識別子で表現）
- ライセンスヘッダはファイル冒頭に不要（LICENSEファイル運用に統一する予定）

### 3.6 テストコード規約

- **1テストケース = 1関数**、命名は `test_<対象関数>_<観点>` （例: `test_rb_push_when_full_returns_error`）
- テストランナーは自前 `main()` で列挙する最小構成（外部フレームワーク不使用）
- AAA パターン（Arrange / Act / Assert）でブロック分け
- テストの失敗時は `stderr` に **どの関数・どの入力・期待値と実測値** を出す

---

## 4. Git・コミット規約

### 4.1 ブランチ

- **`main`**: 常に動く状態を保つ（テスト全通・カバレッジ90%以上）
- 実装作業は `feat/xxx` / `fix/xxx` / `docs/xxx` / `test/xxx` などのfeatureブランチで進める
- ブランチ名は kebab-case、日本語禁止

### 4.2 コミットメッセージ

**Conventional Commits を採用**する。

```
<type>(<scope>): <subject 日本語可・50文字以内>

<body 空行の後、必要なら詳細を書く。何を・なぜ変えたか。改行は72文字目安>

<footer 必要なら Refs / Co-Authored-By など>
```

#### `<type>` 一覧

| type | 用途 |
|---|---|
| `feat` | 新機能・新API追加 |
| `fix` | バグ修正 |
| `test` | テスト追加・修正（本体挙動を変えない） |
| `docs` | ドキュメント（README/AGENTS/仕様書コメント等） |
| `refactor` | 挙動を変えないリファクタ |
| `perf` | パフォーマンス改善（挙動不変） |
| `build` | Makefile・ビルド設定変更 |
| `ci` | CI設定変更 |
| `chore` | その他（設定ファイル・雑務） |

#### `<scope>` の例

- `rb_push` / `rb_pop` など個別関数名
- `ring_buffer` / `test` / `makefile` / `coverage` / `spec` / `opencode` / `serena`

#### 具体例

```
feat(rb_push): 満杯時に-1を返して状態を保持する実装を追加

仕様書 §4.2 に従い、count == capacity の時点で書き込みを拒否する。
tail/count を進めないことをテストでも確認済み。
```

```
test(coverage): rb_peek の NULL チェック分岐を網羅

lcov で 82% → 91% に到達。仕様書 §8.4 の未実施ケース2件を追加。
```

```
fix(rb_pop): 空状態でのpopが count を負値にする不具合を修正

count == 0 の判定が unsigned で誤動作していた。
`if (rb->count == 0) return -1;` を先頭に追加。
Refs: tests/results/2026-07-26_21-30_unit.md
```

### 4.3 コミットのタイミング・粒度

- **1コミット = 1論理変更**。混ぜない（`fix` と `refactor` を1コミットにしない）
- コミット前に必ず:
    1. `make test` が通る
    2. カバレッジが劣化していない（`/unit-test` の最終ラウンド結果を確認）
    3. `git status` で意図しないファイルがステージされていないか確認
- **`--amend` は原則禁止**。修正は新しいコミットで積む（hook 失敗時も新規コミット）
- **`--no-verify` は禁止**（hookはバグを守る大事な壁）

### 4.4 コミット時の禁止事項

- `build/` `tests/coverage/` 内のバイナリ・HTMLをコミットしない（`.gitignore` で除外）
- `.serena/cache/` `.serena/project.local.yml` はコミットしない
- 認証情報・APIキー・トークンは何があってもコミットしない
- **AI生成物であることをコミットメッセージに明記**する（Footer の `Co-Authored-By` で示す）
    ```
    Co-Authored-By: Nemotron-3-Super <noreply@nvidia.com>
    Co-Authored-By: Claude Opus 4.7 (1M context) <noreply@anthropic.com>
    ```

### 4.5 プッシュ・PR

- `main` への **direct push は禁止**（PR経由）
- PRタイトルは Conventional Commits の subject をそのまま流用
- PR本文には:
    - Summary（何を・なぜ）
    - Test plan（テスト結果MD・カバレッジレポートへのリンク）
    - Related spec section（仕様書のどの節に対応するか）
- force push（`--force` / `--force-with-lease`）は自分のfeatureブランチのみ許可

---

## 5. 単体テスト・カバレッジ規約

### 5.1 目標

- **行カバレッジ 90% 以上を常時維持**
- 未達で `main` にマージしない
- 分岐カバレッジも計測はするが、目標は行カバレッジ優先

### 5.2 実行方法

```bash
/unit-test          # 90% 未達なら自動でテストを追加していく
/unit-test --once   # 1回だけ実行
/unit-test --target=95  # 目標カバレッジを95%に
```

詳細は [`.opencode/commands/unit-test.md`](./.opencode/commands/unit-test.md) 参照。

### 5.3 結果の保存

- テスト実行結果MD → `tests/results/YYYY-MM-DD_HH-MM_unit.md`
- カバレッジHTMLレポート → `tests/coverage/index.html`
- カバレッジ raw (.gcov) → `tests/coverage/raw/`
- 過去分は `tests/coverage/archive/` に退避

### 5.4 未カバーを許容するケース

以下は「未カバーだが放置OK」として `tests/results/*.md` に理由を明記:

- **到達不能コード**（`default:` で `abort()` 相当など）
- **防御的コード**（仕様上到達しないが安全のため入れている NULL チェック）
- **プラットフォーム依存分岐**（今回の環境で走らないもの）

それ以外の未カバーは「テストを増やす」を優先。実装が悪いから未カバー、というケースは実装の見直しも検討。

---

## 6. Serena MCPコード解析規約

- 実行: `/serena-analyze [suffix]`
- 保存先: `analysis/YYYY-MM-DD_HH-MM_serena-analysis.md`
- 詳細は [`.opencode/commands/serena-analyze.md`](./.opencode/commands/serena-analyze.md)

### 使い方

- **大幅な実装変更後は必ず1回走らせる**（仕様書との乖離チェック）
- Serena 解析は「読み取り専用」。ここで得た指摘をもとに実装修正する場合は別コミットで
- 解析レポートはGit管理する（過去の変遷を追えるように）

---

## 7. スキル（OpenCodeスラッシュコマンド）追加ルール

- 新規スキルは `.opencode/commands/<name>.md` に配置
- ファイル名 = コマンド名（kebab-case推奨）
- 必ず frontmatter に `description` を書く（TUI表示用）
- 中身は「実行手順・保存先・制約」の3セクションを含める
- スキル追加時は `.opencode/README.md` の一覧表も更新する

---

## 8. LLM/エージェント別の注意

### Nemotron-3-Super（ローカル推論）

- 主に **実装コード生成** に使う
- 仕様書を1回全部読ませてから作業させる（コンテキスト長は十分あるはず）
- コーディング規約（本ファイル §3）はプロンプトに明示的に混ぜる

### Claude Code / OpenCode の Claude

- スキル発火・テスト実行・レビュー・コミット作業に使う
- **勝手にソースを直さない**（`unit-test.md` の制約と同じく、テスト追加のみ）
- 破壊的操作（`git reset --hard`, `git push --force`, `rm -rf`）は利用者確認必須

### Cursor / GitHub Copilot

- 補完用途は制限しない
- ただし本ファイル §3-§4 の規約に反する補完は採用しない

---

## 9. トラブル時のフォールバック

1. **仕様と実装が矛盾** → 仕様書優先。実装を直す前に利用者に一報
2. **テストが不安定（flaky）** → 原因調査。安易に skip しない
3. **カバレッジが 90% に届かない** → §5.4 の許容ケースに該当するか確認。それ以外は追加ラウンド継続
4. **Serena が上手く動かない** → `.serena/cache/` を削除して再アクティベート
5. **どうしても分からない** → 利用者に質問する。勝手に握らない

---

**最終更新**: 2026-07-26  
**バージョン**: 1.0
