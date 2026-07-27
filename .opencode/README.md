# .opencode

OpenCode 用のプロジェクト設定フォルダ。カスタムスラッシュコマンドとエージェントをここに置く。

## ディレクトリ構成

```
.opencode/
├── commands/       # カスタムスラッシュコマンド（/name で起動）
│   ├── unit-test.md
│   └── integration-test.md
├── agents/         # カスタムエージェント（役割・ツール権限・モデルを定義）
└── README.md
```

**注意**: フォルダ名は必ず複数形（`commands` / `agents`）。単数形だと OpenCode が認識してくれん。

## いま使えるコマンド

| コマンド | 説明 |
|---|---|
| `/unit-test [pattern]` | `tests/unit/` 配下の vitest を実行。パターン絞り込み・`--watch`・`--coverage` 対応 |
| `/integration-test [pattern]` | `tests/integration/` 配下の vitest を実行。複数モジュール連携の検証層 |

テスト系コマンドの実行結果は `tests/results/` に Markdown で自動保存される（watch モード除く）。命名規則やフォーマットは [`tests/results/README.md`](../tests/results/README.md) 参照。

## コマンド vs エージェント

| | コマンド | エージェント |
|---|---|---|
| 役割 | 入口（トリガー） | 働き手（実行者） |
| 発火 | ユーザーが `/name` を叩く | 選択 or 別エージェントから呼び出し |
| 中身 | プロンプトのテンプレート | ペルソナ ＋ ツール権限 ＋ モデル |

コマンドは「よく使うプロンプトの短縮」、エージェントは「特定の役割と道具箱を持ったAI人格」。組み合わせて使うのが実運用パターン。

## 新しいコマンドを追加する

`.opencode/commands/<name>.md` を作成。ファイル名がそのままコマンド名になる（例: `deploy.md` → `/deploy`）。

```markdown
---
description: TUI に表示される1行説明
agent: build              # 実行エージェント（任意）
model: anthropic/claude-sonnet-4-6  # モデル上書き（任意）
subtask: false            # サブエージェント強制起動（任意）
---

ここにプロンプト本文。以下のプレースホルダが使える:

- `$ARGUMENTS` — ユーザー引数の全文
- `$1` `$2` — 個別引数
- `` !`shell command` `` — シェル実行結果を埋め込み
- `@path/to/file` — ファイル内容を埋め込み

引数: $ARGUMENTS
```

## 新しいエージェントを追加する

`.opencode/agents/<name>.md` を作成。

```markdown
---
description: このエージェントの役割
mode: subagent            # primary（TUIで切替可） or subagent（呼ばれて動く）
model: anthropic/claude-opus-4-7
tools:
  read: true
  write: false            # false で書き込み禁止
  bash: false
---

システムプロンプト。このエージェントが何者で、何をすべきかを定義する。
```

## 参考リンク

- [OpenCode Commands 公式ドキュメント](https://opencode.ai/docs/commands/)
- プロジェクトルートの `AGENTS.md` — プロジェクト全体の前提とルール
- `SPEC.md` — アプリケーション仕様
