# lmake 仕様

`lmake`(lazy-make)は、ソースファイル内のコメントに埋め込まれたタスク定義を集めて
Makefile を生成し、`make` を実行するツール。Gauche(gosh)で書かれた `/bin/sh` 起動のスクリプト。

## 1. 設定の記述場所と記法

- カレントディレクトリ直下のファイル(`glob "*"`)をすべて走査する。サブディレクトリは探索しない。
- 各ファイルの中から、正規表現 `\(lazy-make-configulation.*?$` にマッチする行を
  設定ブロックの開始マーカーとして検出する。
- マーカー行の `(lazy-make-configulation` より前の部分(例: `# `、` * `)を
  「プレフィックス」として記憶し、後続行の先頭から同じプレフィックスを取り除いて連結する。
  これにより、任意の言語のコメント内(`#`、`/* * */` など)に S 式を書ける。
  プレフィックスが一致しない行はそのまま連結される。
- 連結した文字列を S 式として `read` し、先頭要素 `lazy-make-configulation` を除いた
  残り(`cdr`)を順に `eval` する。1 ファイルに複数の設定ブロックを書ける。
- 読み取れないファイル(バイナリ等)は `<read-error>` / `<system-error>` を捕捉して
  黙ってスキップする。S 式のパース失敗は `ERROR parsing configulation: ...` と
  対象文字列を表示して続行する。

### 記述例(Java)

```java
/*
 * (lazy-make-configulation
 *   (task "default-java" ("sample.class")
 *     "java sample")
 *   (task "sample.class" ((this-file))
 *     (string-append "javac " (this-file)))
 *   (task "clean-java" ()
 *     "rm -f *.class"))
 */
```

## 2. タスク定義

```scheme
(task 名前 (依存...) コマンド...)
```

- **名前**: 文字列。Makefile のターゲット名になる。
- **依存**: 式のリスト。評価結果の文字列が空白区切りで依存として並ぶ。
- **コマンド**: 0 個以上の式。各評価結果が Makefile のレシピ行(タブ始まり)になる。
- 同名タスクを重複定義すると `WARN: duplicate defenision of <名前>` を表示する
  (定義自体はリストに両方追加される)。

定義中で使えるパラメータ:

- `(this-file)` — 現在処理中のファイル名。
- `(this-target)` — 直近に定義されたタスク名(`task` 展開時に設定される)。

依存・コマンドは `eval` されるため、`string-append` など任意の Scheme 式が使える。

## 3. Makefile 生成

- 一時ディレクトリに `lmake.<epoch秒>.<PID>` という名前で Makefile を書き出す
  (実行後の削除はしない)。
- 各タスクは以下の形式で出力される:

```make
名前: 依存1 依存2
	コマンド1
	コマンド2
```

## 4. 実行時の動作

| 起動方法 | 動作 |
|---|---|
| `lmake`(引数なし) | `default` タスクがあれば `make -f <一時Makefile> default` を実行。なければタスク一覧を表示 |
| `lmake <ターゲット>` | `make -f <一時Makefile> <ターゲット>` を実行 |
| `lmake lmake-task-list` | 定義済みタスク名を 1 行ずつ表示(make は実行しない) |

引数が複数あっても最初の 1 つだけがターゲットとして使われる。

## 5. 既知の制約・注意点

- サブディレクトリは走査対象外(カレントディレクトリ直下のみ)。
- 設定は `eval` で実行されるため、走査対象ファイルに書かれた任意の Scheme コードが
  実行される(信頼できるディレクトリでの使用が前提)。
- タスクの出力順は定義の逆順。
- `lmake-task-list` はターゲット名として予約されている。
- 10000 文字を超える行にも対応済み。
