# 縦書きの仕様と実装方法

[English](#vertical-writing-specification-and-implementation)

このフォークの縦書きが、どのような仕様で、なぜその仕様にし、どのように実現しているかをまとめた文書です。
CrossPoint やほかの電子書籍リーダーに、縦書きを独自に実装したい開発者を対象にしています。
使い方と書き込みの手順は [vertical-writing.md](vertical-writing.md) にあります。

内容は、CrossPoint 公式 v2.1.0 を土台にしたこのフォークのコードに基づきます。
表示はパソコン上で描画処理を実行して確認しました。
BOOX Picco の実機では、全体の表示とフリガナを確認しています。ほかの端末では動作を確認していません。

## 基本方針: 横書きの組版結果を90度回転する

縦書き専用の組版処理は作っていません。次の3段階で処理します。

1. 本文領域の幅と高さを入れ替え、横書きの組版をそのまま実行します。
2. 描画時に、座標系全体を右へ90度回転します。
3. 漢字や仮名など、正立させる文字と画像だけを、回転した座標系の中で左へ90度戻して描きます。

![左は組版時の座標系、右は画面。左の図を右へ90度回転すると右の図になる](images/vertical-writing-frame.png)

*左が組版時の座標系、右が画面です。左の図では、英文、括弧、長音記号が通常の横書きと同じ向きになっています。パソコン上で描画した画像で、書体は Noto Serif JP です。*

この方式では、行分割、フリガナ、行揃え、表、罫線、改ページに横書きの処理をそのまま使えます。
括弧、ダッシュ、英文は、回転するだけで縦書きの向きになります。
縦書き用に必要なのは、文字の分類、正立文字の描画、座標の変換にほぼ限られます。
テストと文書を除く変更量は、追加が約730行、削除が約80行です。この中には、文字の選択、設定画面、ページ送りの変更も含まれます。

### 座標の変換

画面の幅を `W`、画面上の矩形の左上を `(x, y)`、大きさを `(w, h)` とします。
回転後の座標系では、`u` が行の進む方向（画面の下向き）、`v` が行の並ぶ方向（画面の左向き）です。

| 変換 | 位置 | 大きさ |
| --- | --- | --- |
| 画面から回転後の座標系 | `u = y`、`v = W - x - w` | `(h, w)` |
| 回転後の座標系から画面 | `x = W - v - h'`、`y = u` | `(h', w')` |

2行目の `w'` と `h'` は、回転後の座標系での幅と高さです。
点は1×1の矩形として扱います。大きさを引かずに計算すると、位置が1画素ずれます。

描画処理には、次の3つの状態があります。

| 状態 | 文字幅の計測 | 座標の回転 | 使う場面 |
| --- | --- | --- | --- |
| `Off` | 横書き | なし | 横書きの本、メニュー |
| `Layout` | 縦書き | なし | 組版 |
| `Draw` | 縦書き | あり | ページの描画 |

`Draw` では、クリップ領域も同時に回転します。
CrossPoint 公式の描画処理は画面の向きの設定に対応しているため、向きの値を1段階変えるだけで回転できました。
状態は、スコープを抜けると元に戻るクラスで切り替えます。描画の途中で処理を終えても、メニューなどが回転したまま残ることはありません。

## 縦書きにする本の判定

設定は `Auto`（初期値）、`Horizontal`、`Vertical` の3つです。
`Auto` では、次の両方を満たす本を縦書きにします。

- OPF の `<spine>` に `page-progression-direction="rtl"` がある。
- 本の言語が日本語（`ja`、`jpn`）または中国語（`zh`、`zho`）である。`ja-JP` や `zh_Hant` のような地域や文字の指定は無視し、大文字と小文字も区別しない。

言語を条件に加えたのは、アラビア語やヘブライ語の横書きの本も、右から左へページを進めるためです。
CSS の `writing-mode` は参照しません。OPF だけで判定すれば、章の本文と CSS を読む前に、本全体の書字方向が決まります。
その代わり、OPF に指定がない縦書きの本は横書きになり、読者が `Vertical` を選ぶ必要があります。
また、章ごとに縦書きと横書きを切り替えることはできません。

## 文字の向きと位置

### 正立させる文字と回転させる文字

文字列を、向きが同じ文字の連なりに分けて描画します。

| 扱い | 対象 |
| --- | --- |
| 正立 | 漢字、仮名、ハングル、全角英数字、`、。，．・！？；` など、「行とともに回転」にない全角文字 |
| 正立し、送り幅を1文字分に固定 | `※`、`①`、`Ⅲ`、`№`、`℃`、`‼`、`⁉`、`■`、`★`、`♪` など、全角幅で使われる記号 |
| 縦中横 | 前後に英文字や半角記号が付かない、1～2桁の半角数字 |
| 行とともに回転 | 英文、3桁以上の半角数字、括弧類、`ー`、`—`、`―`、`…`、`‥`、`〜`、`～`、`：`、`＝`、`＜`、`＞`、`－`、引用符など、上のどれにも当てはまらない文字 |

記号の送り幅を固定するのは、書体によって字幅が異なり、行の中で間隔がばらつくためです。
正確な文字の範囲は `VerticalText.h` の `isFullWidth()`、`rotatesWithLine()`、`isUprightSymbol()` にあります。
表は日本語の本で使われる文字を中心に独自に作りました。網羅的な分類が必要な場合は、[UAX #50](https://www.unicode.org/reports/tr50/) の `Vertical_Orientation` を使う方法もあります。

### 縦中横

`8月26日` の `8` と `26` は、それぞれ1文字分の枠に横に並べ、中央にそろえます。
`2026年` の `2026`、`5G`、`10%`、`12:30` は、連なり全体を回転させます。
数字だけを抜き出すと、`5G` の `5` が正立して `G` が倒れるためです。
CSS の `text-combine-upright` は参照しません。

### 正立文字の位置

1文字分の枠（em ボックス）は、ベースラインの上に88%、下に12%とします。
したがって、枠の中央はベースラインより38%上にあります。
正立文字は、行の幅方向ではこの中央にそろえ、行の進む方向では枠の先頭から88%の位置に文字のベースラインを置きます。
英文のベースラインは通常の横書きと同じなので、正立文字と英文が混在しても行の中心がほぼそろいます。

### 句読点

横書き用の `、。，．` は枠の左下にあるため、縦書きでは右上に移動します。
移動量を固定せず、字面の左右の余白と上下の余白をそれぞれ入れ替えます。

- 右への移動量: `字幅 - (2 × 左の余白 + 字面の幅)`
- 上への移動量: 枠の上下の中央を基準に、字面を上下対称の位置へ移す量

この計算では、句読点が枠の中央にある書体（繁体字中国語の書体など）では移動量がほぼ0になり、中央の位置が保たれます。

### 小書き仮名

`っ`、`ゃ`、`ュ`、`ヶ`、アイヌ語用の `ㇰ` などは、文字サイズの11%だけ右へ、10%だけ上へ移動します。
この値は [crosspoint-jp](https://github.com/zrn-ns/crosspoint-jp) から採用しました。同プロジェクトが、7書体の縦書き用字形と通常の字形の位置の差を測って求めた平均値です。
移動するのは描画位置だけなので、送り幅と行分割には影響しません。

## 行と段落

### 禁則処理

行分割は CrossPoint 公式の処理を使い、行頭・行末に置けない文字の表を [日本語組版処理の要件](https://www.w3.org/TR/jlreq/) などに沿って補いました。横書きの本にも適用されます。

- 行頭禁則に追加した主な文字: `ー`、小書き仮名、`・`、`々`、`ゝ`、`〜`、`‼`、`℃`、`％`、半角の `｡､･`
- 行末禁則に追加した主な文字: `〝`、`￥`、`$`、`№`、`〒`

禁則に当たる場合は、その位置で行を分けず、前の文字とともに次の行へ送ります。
句読点を行の外にはみ出させる「ぶら下げ」と、連続する約物の間隔を詰める処理は行いません。
`……` や `――` は途中で分割しません。
両端揃えで余った空きは、通常の横書きと同じように文字の間へ均等に配分します。

### 字下げ

段落が全角スペースで始まる場合は、字下げの設定を適用しません。適用すると、2文字分下がってしまうためです。横書きの本にも適用されます。

### フリガナ

フリガナは、親文字の半分の大きさで行の右側に置きます。
横書きで親文字の上に置いたものが、回転によって右側に移ります。
親文字との位置合わせ、長いフリガナのはみ出しの処理、フリガナの途中で行を分けない処理は、CrossPoint 公式と同じです。
フリガナの文字にも、正立、小書き仮名の移動、`ー` の回転を適用します。
フリガナがある行だけ行の幅が広がるため、行の間隔が一定にならない場合があります。

### 傍線と取り消し線

横書きの下線を回転すると行の左側に付くため、縦書きでは枠の右端のすぐ外側に移します。
取り消し線は、枠の中央に引きます。

## CSS、画像、表

### 余白と罫線の辺

CSS の `margin-top` や `border-left` は、画面上の辺を指します。
縦書きを前提に作られた本では、組版の前に、指定された辺を回転後の座標系に合わせて入れ替えます。

| CSS の辺 | 縦書きでの意味 | 組版時に使う辺 |
| --- | --- | --- |
| 上 | 行の先頭 | 左 |
| 右 | 前の段落の側 | 上 |
| 下 | 行の末尾 | 右 |
| 左 | 次の段落の側 | 下 |

横書き用の本を `Vertical` で強制的に縦書きにした場合は、入れ替えません。
横書き用の CSS では、`margin-top` が前の段落との間隔を表すことが多いためです。
両者は、前述の `Auto` の条件を満たすかどうかで区別します。

### 画像

画像は正立させます。
組版時には画像の幅と高さ、CSS の `width` と `height` を入れ替えて必要な領域を求め、描画時だけ座標の回転を解除します。

### 表とリスト

表は全体が回転します。行は右から左へ、同じ行のセルは上から下へ並びます。
水平線 `<hr>` は縦の線になります。
番号付きリストの `1.` は、半角のピリオドが付くため回転します。

## 操作

| 操作 | 縦書きの本での動作 |
| --- | --- |
| タップ | 横書きと左右が逆になり、左側が次のページ |
| スワイプ | 左から右へ動かすと次のページ |
| 進捗バー | 右から左へ伸びる |
| ページ送りボタン | 初期設定では横書きと同じ。側面と前面のボタンごとに、設定で前後を入れ替えられる |
| 端末の傾き | 横書きと同じ |
| 文字の選択 | 上下のキーで同じ行の前後の語、左右のキーで隣の行へ移動 |
| リンクのタップ | 細い注番号も押せるように、行の進む方向へ判定範囲を広げる |

ボタンの前後を自動で入れ替えないのは、端末によってボタンの配置が異なるためです。
BOOX Picco の音量ボタンは上下に並んでいるため、入れ替えると直感に反します。
左右の側面や画面の下に左右のボタンがある端末では、ページの進む向きと合わせたほうが自然な場合があるため、設定で選べるようにしました。

リンクの位置は、組版の完了時に画面の座標へ変換して保存します。タップの判定で座標の変換を意識する必要がなくなります。

## 組版結果の保存

CrossPoint は、組版の結果をファイルに保存して再利用します。縦書きでは次の項目を追加しました。

| ファイル | 追加した項目 | 用途 |
| --- | --- | --- |
| `book.bin` | `pageProgressionRtl`（`bool`、メタデータの文字列の後） | `Auto` の判定 |
| `section.bin` のヘッダー | `writingMode`（`u8`） | 設定が変わったときの再組版 |
| `section.bin` の各ページの先頭 | `verticalWidth`（`u16`、0 は横書き） | ページの向きと回転の基準 |

ページ自体に向きを記録しているため、描画時に設定や本の情報を参照する必要はありません。
版番号は、CrossPoint 公式と重ならないように離れた値から始めています。

## 参考にした部分と独自に決めた部分

縦書きの機能の内容は [zrn-ns/crosspoint-jp](https://github.com/zrn-ns/crosspoint-jp) を参考にしています。
同プロジェクトは MIT License で公開されています（Copyright (c) 2025 Dave Allie、Copyright (c) 2025 aBER）。
組版と描画のコードは移植せず、新しく実装しました。
次の表は、同プロジェクトのコミット `e38baecc` との比較です。

| 項目 | crosspoint-jp | このフォーク |
| --- | --- | --- |
| 設定の3択、右から左へ伸びる進捗バー | あり | 同じ仕様 |
| 自動判定 | OPF の方向と言語コード | 同じ条件。`ja-JP` のような言語コードにも対応 |
| 1～2桁の数字の縦中横 | あり | 同じ仕様 |
| 小書き仮名の移動 | 右11%、上10% | 同じ値 |
| 全角スペースによる字下げの調整 | あり | 同じ仕様 |
| 組版 | 縦書き専用の列の組版 | 横書きの組版を回転 |
| 約物の字形 | フォントに縦書き用字形があれば使用 | 通常の字形を回転または移動 |
| 字間 | 縦書き専用の設定 | 横書きと共通の設定 |
| 書体、行間などの設定 | 縦書きと横書きで別 | 共通 |
| ページ送りボタン | 縦書きでは常に前後が逆 | 設定で選択。初期値は横書きと同じ |

## 採用しなかった方式

- **縦書き専用の組版処理**: 字間や行の組み方を縦書きに合わせて細かく調整できます。一方で、フリガナ、表、行分割などを横書きとは別に実装し、CrossPoint 公式の更新のたびに両方を保守する必要があります。このフォークは、CrossPoint 公式の更新を取り込みやすいことを優先しました。
- **フォントの縦書き用字形（OpenType の `vert`）**: 約物の形と位置は最も正確になります。ただし、CrossPoint 公式のフォント形式には縦書き用字形が含まれないため、フォント形式の拡張と、利用者によるフォントの再作成が必要です。
- **縦書き専用の設定**: 文字サイズや行間を縦書きだけ変えられます。一方で設定項目が大幅に増えるため、共通にしました。

## 既知の制限

- `ー` や `〜` は通常の字形を回転するため、明朝体などでは、縦書き用字形と筆の形が異なる場合があります。
- 半角の `!?`、3桁以上の半角数字、番号付きリストの番号は、横に倒して表示します。
- 半角片仮名、`×`、`÷`、`±`、矢印、一部の絵文字も横に倒して表示します。`→` は下向きに見えます。
- アラビア文字やインド系文字など、字形の合成が必要な文字は、横に倒して表示します。
- 圏点（`text-emphasis`）と割注には対応していません。圏点の付いた文字は、圏点なしで表示します。
- CSS の `writing-mode`、`text-orientation`、`text-combine-upright` は参照しません。
- 約物のぶら下げ、連続する約物の詰め、和文と英文の間の空きの調整は行いません。
- 縦書きでは、ドロップキャップと Focus Reading を使いません。
- `Writing Mode` は、本を開いた画面の文字設定パネルからは変更できません。

## 独自に実装する場合の手順

横書きの組版処理がすでにあるソフトウェアでは、次の順序で実装すると、段階ごとに結果を確認できます。

1. 本文領域の縦横を入れ替えて組版し、描画時に全体を回転します。この段階で、英文と括弧は正しい向きになります。
2. 漢字と仮名を正立させます。文字幅の計測と描画で同じ分類関数を使ってください。分類がずれると、行の長さが合わなくなります。
3. 句読点、小書き仮名、縦中横の位置を調整します。
4. 画像を正立させ、余白と罫線の辺を入れ替えます。
5. リンク、文字の選択、ハイライトなど、画面の座標を受け取る処理を変換します。
6. ページ送りの方向、進捗バー、自動判定、保存形式を対応させます。

確認には、次の内容を含む本が役立ちます。

- `8月26日`、`2026年`、`5G` が混在する文
- `「ー」`、`……`、連続する括弧、行頭と行末の句読点
- 親文字より長いフリガナ、行の先頭と末尾のフリガナ
- 上下左右の余白がすべて異なる段落、枠線付きの段落
- 縦長と横長の画像、改ページをまたぐ表
- 横書きの本（既存の表示が変わっていないことの確認）

画面の一部だけを描画する方式や、画面の向きを変えた状態でも確認してください。クリップ領域の回転を忘れると、これらの場合だけ文字が欠けます。

## 実装箇所

| ファイル | 内容 |
| --- | --- |
| `lib/GfxRenderer/VerticalText.h`（新規） | 文字の分類、画面と回転後の座標の変換 |
| `lib/Epub/Epub/VerticalLayout.h`（新規） | 自動判定、CSS の辺の入れ替え、リンク座標の変換 |
| `GfxRenderer::setVerticalMode()`、`drawVerticalText()` | 座標の回転と正立文字の描画 |
| `Page.h` の `VerticalPageScope` | ページ描画時の切り替え |
| `ChapterHtmlSlimParser::enableVertical()` | 組版領域の縦横の入れ替え |
| `Section.cpp` | 縦書きの判定結果をパーサーへ渡す処理、保存形式の版番号 |
| `CjkBreaks.cpp`、`ParsedText::resolveFirstLineIndent()` | 禁則文字の追加、字下げの調整 |
| `TextBlock::render()` | 傍線と取り消し線の位置 |
| `ClipSelectionActivity`、`EpubReaderUtils::linkAtPoint()` | 文字の選択とリンクのタップ |
| `EpubReaderActivity::loop()`、`BaseTheme::drawStatusBar()` | タッチによるページ送りと進捗バーの向き |
| `ReaderUtils::detectPageTurn()` | ページ送りボタンの向き |
| `test/vertical_text/VerticalTextTest.cpp`、`test/test_vertical_page_turn.py` | 自動テスト |

---

# Vertical writing: specification and implementation

[日本語](#縦書きの仕様と実装方法)

This document describes how vertical writing (tategaki) behaves in this fork, why it behaves that way, and how it is implemented.
It is written for developers who want to add vertical writing to CrossPoint or to another e-reader on their own.
Usage and flashing instructions are in [vertical-writing.md](vertical-writing.md) (in Japanese).

The content follows the code of this fork, which is based on the official CrossPoint v2.1.0.
The output was checked by running the rendering code on a computer.
On a real BOOX Picco, the overall appearance and furigana have been checked. No other device has been tested.

## Approach: turn the horizontal layout by 90 degrees

There is no separate layout engine for vertical text. A page is made in three steps.

1. Swap the width and height of the text area and run the ordinary horizontal layout.
2. When drawing, turn the whole coordinate system 90 degrees clockwise.
3. Within the turned coordinate system, turn only images and the characters that must stay upright, such as kanji and kana, back by 90 degrees.

![Left: the coordinate system during layout. Right: the screen. Turning the left picture 90 degrees clockwise gives the right one](images/vertical-writing-frame.png)

*Left: the coordinate system during layout. Right: the screen. In the left picture, Latin text, brackets, and the long vowel mark have the same orientation as in ordinary horizontal text. The pictures were rendered on a computer with Noto Serif JP.*

With this approach, the horizontal code for line breaking, furigana, alignment, tables, rules, and page breaks is used as is.
Brackets, dashes, and Latin text get their vertical orientation from the rotation alone.
What remains is mostly character classification, drawing upright characters, and converting coordinates.
Excluding tests and documents, the change adds about 730 lines and removes about 80. This includes text selection, settings, and page turning.

### Coordinate conversion

Let `W` be the screen width, `(x, y)` the top left corner of a rectangle on the screen, and `(w, h)` its size.
In the turned frame, `u` runs along the line (down the screen) and `v` runs across the lines (to the left on the screen).

| Conversion | Position | Size |
| --- | --- | --- |
| Screen to turned frame | `u = y`, `v = W - x - w` | `(h, w)` |
| Turned frame to screen | `x = W - v - h'`, `y = u` | `(h', w')` |

In the second row, `w'` and `h'` are the width and height in the turned frame.
Treat a point as a 1×1 rectangle. Leaving out the size shifts the result by one pixel.

The renderer has three states.

| State | Text measurement | Rotation | Used for |
| --- | --- | --- | --- |
| `Off` | Horizontal | No | Horizontal books, menus |
| `Layout` | Vertical | No | Layout |
| `Draw` | Vertical | Yes | Drawing a page |

`Draw` also turns the clip rectangle.
CrossPoint's renderer already supports screen orientations, so the rotation only required moving the orientation value by one step.
The state is set by a scope object that restores the previous state when it is destroyed. Even if drawing ends early, menus are never left rotated.

## Which books are vertical

The setting has three values: `Auto` (default), `Horizontal`, and `Vertical`.
With `Auto`, a book is vertical when both of these are true.

- `<spine>` in the OPF has `page-progression-direction="rtl"`.
- The language of the book is Japanese (`ja`, `jpn`) or Chinese (`zh`, `zho`). Region and script subtags, as in `ja-JP` and `zh_Hant`, are ignored, and so is letter case.

The language is part of the condition because horizontal books in Arabic and Hebrew also turn their pages from right to left.
The CSS `writing-mode` property is not read. Using only the OPF settles the writing direction of the whole book before any chapter or CSS file is read.
The drawback is that a vertical book without this attribute opens as horizontal, and the reader has to choose `Vertical`.
It is also not possible to mix vertical and horizontal chapters in one book.

## Character orientation and position

### Upright and rotated characters

Text is split into runs of characters that share an orientation, and drawn run by run.

| Treatment | Characters |
| --- | --- |
| Upright | Kanji, kana, Hangul, fullwidth letters and digits, and fullwidth characters not listed under "Rotated with the line", such as `、。，．・！？；` |
| Upright, with the advance fixed to one em | Symbols used at full width, such as `※`, `①`, `Ⅲ`, `№`, `℃`, `‼`, `⁉`, `■`, `★`, `♪` |
| Tate-chu-yoko (horizontal in vertical) | One or two halfwidth digits with no Latin letters or halfwidth symbols next to them |
| Rotated with the line | Latin text, three or more halfwidth digits, brackets, `ー`, `—`, `―`, `…`, `‥`, `〜`, `～`, `：`, `＝`, `＜`, `＞`, `－`, quotation marks, and anything not covered above |

The advance of symbols is fixed because their width differs between typefaces, which would make the spacing in a line uneven.
The exact ranges are in `isFullWidth()`, `rotatesWithLine()`, and `isUprightSymbol()` in `VerticalText.h`.
The table was made for this fork and centers on characters found in Japanese books. If you need complete coverage, consider the `Vertical_Orientation` property of [UAX #50](https://www.unicode.org/reports/tr50/).

### Tate-chu-yoko

In `8月26日`, `8` and `26` are each set horizontally in a one-em cell and centered.
In `2026年`, `5G`, `10%`, and `12:30`, the whole run of halfwidth characters is rotated.
If digits were picked out on their own, the `5` in `5G` would stand upright while the `G` lay on its side.
The CSS `text-combine-upright` property is not read.

### Position of upright characters

The em box extends 88% of an em above the baseline and 12% below it, so its middle is 38% above the baseline.
Across the line, upright characters are centered on this middle. Along the line, the baseline of the character is placed 88% of an em from the start of its cell.
Latin text keeps its ordinary baseline, so upright and rotated text stay roughly centered on the same line.

### Punctuation

In horizontal glyphs, `、。，．` sit at the lower left of the em box. In vertical text they move to the upper right.
Instead of a fixed offset, the left and right margins of the ink are exchanged, and so are the top and bottom margins.

- Offset to the right: `advance - (2 × left margin + ink width)`
- Offset upward: the distance that mirrors the ink about the horizontal center line of the em box

In typefaces that already center these marks, such as those for Traditional Chinese, the offsets are close to zero and the marks stay centered.

### Small kana

`っ`, `ゃ`, `ュ`, `ヶ`, the small kana for Ainu such as `ㇰ`, and similar characters move right by 11% of the em and up by 10%.
These values come from [crosspoint-jp](https://github.com/zrn-ns/crosspoint-jp). That project obtained them by averaging the measured offsets between the vertical and ordinary glyphs of seven typefaces.
Only the drawing position changes, so advances and line breaks are not affected.

## Lines and paragraphs

### Line breaking rules (kinsoku)

Line breaking uses the official CrossPoint code. The tables of characters that may not start or end a line were extended, mainly following [Requirements for Japanese Text Layout](https://www.w3.org/TR/jlreq/). This also applies to horizontal books.

- Main additions that may not start a line: `ー`, small kana, `・`, `々`, `ゝ`, `〜`, `‼`, `℃`, `％`, halfwidth `｡､･`
- Main additions that may not end a line: `〝`, `￥`, `$`, `№`, `〒`

Where a break is not allowed, the character moves to the next line together with the one before it.
Punctuation never hangs outside the line, and the space between consecutive punctuation marks is not reduced.
`……` and `――` are never split.
In justified text, the remaining space is distributed evenly between characters, as in ordinary horizontal text.

### Indentation

If a paragraph starts with an ideographic space, the indent setting is not applied. Otherwise the paragraph would be indented twice. This also applies to horizontal books.

### Furigana

Furigana is set at half the size of the base text, on the right side of the line.
The horizontal layout places it above the base text, and the rotation moves it to the right.
Alignment with the base text, handling of furigana longer than its base, and keeping a ruby group on one line are the same as in the official CrossPoint.
The rules for upright characters, small kana, and rotating `ー` also apply to furigana.
Only lines with furigana become wider, so the space between lines may not be uniform.

### Underline and strikethrough

A rotated underline would end up on the left of the line, so in vertical text it is moved to just outside the right edge of the em box.
Strikethrough runs through the middle of the em box.

## CSS, images, and tables

### Margin and border sides

CSS properties such as `margin-top` and `border-left` name sides of the screen.
For books made for vertical reading, the sides are changed to match the turned frame before layout.

| CSS side | Meaning in vertical text | Side used in layout |
| --- | --- | --- |
| Top | Start of the line | Left |
| Right | Toward the previous paragraph | Top |
| Bottom | End of the line | Right |
| Left | Toward the next paragraph | Bottom |

The sides are not changed when a horizontal book is forced to be vertical with `Vertical`.
In CSS written for horizontal text, `margin-top` usually means the space after the previous paragraph.
The two cases are told apart by whether the book meets the conditions for `Auto` described above.

### Images

Images stay upright.
Layout swaps the width and height of the image, as well as the CSS `width` and `height`, to reserve the right space. The rotation is switched off only while the image is drawn.

### Tables and lists

Tables are rotated as a whole. Rows run from right to left, and the cells of a row from top to bottom.
A horizontal rule (`<hr>`) becomes a vertical line.
Numbers in ordered lists, such as `1.`, are rotated because they include a halfwidth period.

## Controls

| Control | Behavior in vertical books |
| --- | --- |
| Tap | Left and right are the reverse of horizontal books, so the left side is the next page |
| Swipe | Left to right goes to the next page |
| Progress bar | Grows from right to left |
| Page-turn buttons | Same as in horizontal books by default. Settings can swap previous and next, separately for the side and front buttons |
| Tilt | Same as in horizontal books |
| Text selection | Up and down move to the previous and next word in the line. Left and right move to the neighboring line |
| Link taps | The touch area is extended along the line so that narrow note markers can be tapped |

The buttons are not swapped automatically because their arrangement differs between devices.
The volume buttons of the BOOX Picco are stacked vertically, so swapping them feels wrong.
On devices with buttons on the left and right sides or below the screen, matching the direction of the pages can feel more natural, so this is a setting.

Link positions are converted to screen coordinates when layout finishes, and saved that way. Tap handling therefore does not need to convert them.

## Stored layout

CrossPoint saves layout results to files and reuses them. Vertical writing adds these fields.

| File | Added field | Purpose |
| --- | --- | --- |
| `book.bin` | `pageProgressionRtl` (`bool`, after the metadata strings) | Decision for `Auto` |
| `section.bin` header | `writingMode` (`u8`) | New layout when the setting changes |
| Start of each page in `section.bin` | `verticalWidth` (`u16`, 0 for horizontal) | Direction of the page and origin of the rotation |

Because each page records its own direction, drawing does not need to look at the settings or the book.
Version numbers start from values far from those of the official CrossPoint so that they do not collide.

## What was adopted and what was decided here

The set of vertical writing features follows [zrn-ns/crosspoint-jp](https://github.com/zrn-ns/crosspoint-jp).
That project is released under the MIT License (Copyright (c) 2025 Dave Allie, Copyright (c) 2025 aBER).
Its layout and drawing code was not ported. This fork implements them anew.
The table compares this fork with commit `e38baecc` of that project.

| Item | crosspoint-jp | This fork |
| --- | --- | --- |
| Three-way setting, progress bar growing from right to left | Yes | Same behavior |
| Automatic detection | OPF direction and language code | Same conditions. Also accepts codes such as `ja-JP` |
| Tate-chu-yoko for one or two digits | Yes | Same behavior |
| Small kana offset | 11% right, 10% up | Same values |
| No extra indent after an ideographic space | Yes | Same behavior |
| Layout | Separate column layout for vertical text | Rotated horizontal layout |
| Punctuation glyphs | Vertical glyphs, if the font has them | Ordinary glyphs, rotated or moved |
| Character spacing | Setting for vertical text | Same setting as horizontal text |
| Typeface, line spacing, and similar settings | Separate for vertical and horizontal | Shared |
| Page-turn buttons | Always swapped in vertical books | Selectable. The default is the same as in horizontal books |

## Alternatives not used

- **A separate vertical layout engine**: It allows spacing and line composition to be tuned for vertical text. However, furigana, tables, and line breaking must be implemented separately from horizontal text, and both versions must be maintained with every update from the official CrossPoint. This fork gives priority to easy merging of those updates.
- **Vertical glyphs in the font (OpenType `vert`)**: They give the most accurate shape and position for punctuation. However, CrossPoint's font format does not contain them, so the format would have to be extended and users would have to rebuild their fonts.
- **Separate settings for vertical text**: They would allow a different font size or line spacing in vertical books only. They would also add many settings, so the settings are shared.

## Known limitations

- `ー` and `〜` are rotated ordinary glyphs. In serif (Mincho) and some other typefaces, the shape of the stroke can differ from the vertical glyph.
- Halfwidth `!?`, three or more halfwidth digits, and the numbers of ordered lists are drawn sideways.
- Halfwidth katakana, `×`, `÷`, `±`, arrows, and some emoji are also drawn sideways. `→` appears to point down.
- Scripts that need glyph shaping, such as Arabic and Indic scripts, are drawn sideways.
- Emphasis marks (`text-emphasis`) and warichu (inline notes in two lines) are not supported. Text with emphasis marks is shown without them.
- The CSS properties `writing-mode`, `text-orientation`, and `text-combine-upright` are not read.
- There is no hanging punctuation, no tightening of consecutive punctuation, and no adjustment of the space between Japanese and Latin text.
- Drop caps and Focus Reading are not used in vertical text.
- `Writing Mode` cannot be changed from the text settings panel inside an open book.

## Steps for your own implementation

If your software already has a horizontal layout engine, this order lets you check the result at each step.

1. Swap the width and height of the text area for layout, and rotate everything when drawing. Latin text and brackets are now oriented correctly.
2. Set kanji and kana upright. Use the same classification function for measuring and drawing. If they disagree, line lengths will be wrong.
3. Adjust the position of punctuation, small kana, and tate-chu-yoko.
4. Set images upright, and convert the margin and border sides.
5. Convert everything that receives screen coordinates, such as links, text selection, and highlights.
6. Handle the page-turn direction, progress bar, automatic detection, and stored data.

Test books should include the following.

- Sentences that mix `8月26日`, `2026年`, and `5G`
- `「ー」`, `……`, consecutive brackets, and punctuation at the start and end of lines
- Furigana longer than its base text, and furigana at the start and end of a line
- Paragraphs with four different margins, and paragraphs with a border
- Portrait and landscape images, and tables that continue on the next page
- Horizontal books, to confirm that their appearance has not changed

Also test partial screen drawing and other screen orientations. If the clip rectangle is not rotated, characters are cut off only in these cases.

## Where it is implemented

| File | Content |
| --- | --- |
| `lib/GfxRenderer/VerticalText.h` (new) | Character classification, conversion between the screen and the turned frame |
| `lib/Epub/Epub/VerticalLayout.h` (new) | Automatic detection, conversion of CSS sides and link positions |
| `GfxRenderer::setVerticalMode()`, `drawVerticalText()` | Rotation and drawing of upright characters |
| `VerticalPageScope` in `Page.h` | Switching the state while a page is drawn |
| `ChapterHtmlSlimParser::enableVertical()` | Swapping the width and height of the layout area |
| `Section.cpp` | Passing the decision to the parser, version number of the stored layout |
| `CjkBreaks.cpp`, `ParsedText::resolveFirstLineIndent()` | Additional line breaking characters, indentation |
| `TextBlock::render()` | Position of underline and strikethrough |
| `ClipSelectionActivity`, `EpubReaderUtils::linkAtPoint()` | Text selection and link taps |
| `EpubReaderActivity::loop()`, `BaseTheme::drawStatusBar()` | Direction of touch page turning and the progress bar |
| `ReaderUtils::detectPageTurn()` | Direction of the page-turn buttons |
| `test/vertical_text/VerticalTextTest.cpp`, `test/test_vertical_page_turn.py` | Automated tests |
