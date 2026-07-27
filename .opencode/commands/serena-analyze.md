---
description: Serena MCP を使ってこのプロジェクトのコード構造を解析し、結果を Markdown で保存する
agent: build
---

# Serena コード解析

Serena MCP（`mcp__serena__*`）のシンボリック解析ツールを使って、このプロジェクトのソースコード構造をトークン効率よく把握し、結果を `analysis/` フォルダに Markdown で残す。

## 実行手順

1. **Serena をアクティベート**
   - `mcp__serena__activate_project` にプロジェクトルート（`/Users/takuromurakami/Documents/Web/ring_buffer_ai_unittest`）を渡す
   - 初回は `mcp__serena__onboarding` を走らせて言語検出・プロジェクトメモリを作る（2回目以降は不要）

2. **ディレクトリ構造の把握**
   - `mcp__serena__list_dir`（or `find_file`）でプロジェクト直下を眺め、ソースファイル（`*.c` / `*.h` / `*.py` / `*.ts` など）を抽出
   - 仕様書（`*_spec.md` / `SPEC.md`）があれば場所だけメモしておく（本文は要約時に必要な部分のみ読む）

3. **シンボル一覧の取得**
   - 各ソースファイルに対して `mcp__serena__get_symbols_overview` を呼び、トップレベルのシンボル（関数・構造体・型定義など）を取得
   - **`Read` で丸ごと読むのは禁止**。Serena のシンボリックツールでピンポイントに拾う

4. **重要関数の中身を確認**
   - 仕様書があるなら仕様書の API 一覧と突き合わせて、実装済み／未実装／シグネチャ違いを分類
   - 気になる関数だけ `mcp__serena__find_symbol` を `include_body=true` で読む
   - 参照関係を知りたい時は `mcp__serena__find_referencing_symbols`

5. **解析結果を Markdown で保存**
   - 保存先: `analysis/YYYY-MM-DD_HH-MM_serena-analysis.md`
   - 日時は `!\`date "+%Y-%m-%d_%H-%M"\`` で取得
   - `analysis/` が無ければ作る
   - 引数 `$ARGUMENTS` にファイル名の suffix を書けばそれを末尾に付ける（例: `pre-review` → `..._serena-analysis_pre-review.md`）

## 保存する Markdown の項目

```markdown
# Serena コード解析レポート

- **プロジェクト**: <プロジェクト名>
- **解析日時**: YYYY-MM-DD HH:MM
- **対象**: <解析したファイル一覧>

## 1. プロジェクト構造
（ディレクトリツリー簡易版 / 主要ファイルの役割）

## 2. 仕様書とのマッピング（仕様書がある場合のみ）
| 仕様書のAPI | 実装ファイル | 実装状況 | 備考 |

## 3. シンボル一覧
### <ファイル名>
- <関数/構造体/型>: シグネチャ・簡易説明

## 4. 気になった点 / TODO
- コード品質・仕様乖離・未実装・改善余地など

## 5. 次のアクション提案
（テスト追加・リファクタ・仕様書更新など）
```

## 制約

- **ソースコードは修正しない**。読み取り解析のみ
- Serena のシンボリックツール優先。`Read` / `Grep` は補助的にのみ使う
- ソースコードが1つも無いプロジェクトの場合は、仕様書のみを対象に「実装未着手」として1〜2章だけ埋めて保存する

引数: $ARGUMENTS
