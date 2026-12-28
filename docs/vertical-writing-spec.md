# 縦書きの仕様と実装方法

[English](#vertical-writing-specification-and-implementation)

このフォークの縦書きについて、仕様、その仕様にした理由、実装方法をまとめた文書です。
CrossPoint やほかの電子書籍リーダーに、縦書きを独自に実装したい開発者を対象にしています。
使い方と書き込みの手順は [vertical-writing.md](vertical-writing.md) にあります。

この文書の内容は、CrossPoint 公式 v2.1.0 から派生したこのフォークのコードに基づいています。
表示はパソコン上で描画処理を実行して確認しました。
BOOX Picco の実機では、全体の表示、フリガナ、圏点、傍線、CSS による縦中横、行の中の外字画像を確認しています。ほかの端末では動作を確認していません。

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
テストと文書を除く変更量は、追加が約1,280行、削除が約100行です。この中には、文字の選択、設定画面、ページ送りの変更も含まれます。

### 座標の変換

画面の幅を `W`、画面上の矩形の左上を `(x, y)`、大きさを `(w, h)` とします。
回転後の座標系では、`u` が行の進む方向（画面の下向き）、`v` が行の並ぶ方向（画面の左向き）です。

| 変換 | 位置 | 大きさ |
| --- | --- | --- |
| 画面から回転後の座標系 | `u = y`、`v = W - x - w` | `(h, w)` |
| 回転後の座標系から画面 | `x = W - v - h'`、`y = u` | `(h', w')` |

2行目の `w'` と `h'` は回転後の座標系での幅と高さです。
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
| 縦中横 | 1～2桁の半角数字、`5G` のような1桁の数字と大文字1字、数字に続く `°C` と `°F`、`!?`、`!!`、`??`、`?!`。CSS で縦中横を指定した、4文字までの半角文字 |
| 1字ずつ正立 | 3桁以上の半角数字、小数、桁区切りのある数字と、数字に付く `%`、`£`、`×`、`/` などの半角記号 |
| 行とともに回転 | 英文、英文に含まれる数字、括弧類、`-`、`:`、`ー`、`—`、`―`、`…`、`‥`、`〜`、`～`、`：`、`＝`、`＜`、`＞`、`－`、引用符など、上のどれにも当てはまらない文字 |

記号の送り幅を固定するのは、書体によって字幅が異なり、行の中で間隔がばらつくためです。
正確な文字の範囲は `VerticalText.h` の `isFullWidth()`、`rotatesWithLine()`、`isUprightSymbol()`、`isUprightSign()` にあります。
表は日本語の本で使われる文字を中心に独自に作りました。網羅的な分類が必要な場合は、[UAX #50](https://www.unicode.org/reports/tr50/) の `Vertical_Orientation` を使う方法もあります。

### 半角数字と縦中横

半角の文字が続く範囲を調べ、数字と記号だけでできている場合は正立させます。
単語、URL、型番のように英字を含む場合は、`5G` や `25°C` などの例外を除き、数字も含めて範囲全体を回転させます。

| 例 | 表示 |
| --- | --- |
| `8月26日`、`5G` | 1～2桁の数字と、1桁の数字に続く大文字1字は、1文字分の枠に横に並べる（縦中横） |
| `2026年`、`10,000`、`3.5` | 3桁以上の数字と、数字の間に `,` や `.` がある数字は、1字ずつ縦に並べる |
| `10-20`、`2026-12-26`、`12:30`、`(10)` | 数字は上の規則で正立させ、ハイフン、コロン、括弧は回転させる。ハイフンは縦の線になる |
| `10%`、`£20`、`5×3`、`1/2` | 記号も1字ずつ正立させる |
| `25°C` | `25` と `°C` をそれぞれ縦中横にする |
| `COVID-19`、`iPhone15`、`1990’s`、`A4`、`10km`、`https://example.com/2026/` | 全体を回転させる |

- 英字を認めるのは1桁の数字に続く大文字1字と、`°` に続く `C` と `F` だけです。`15G`、`3.5G`、`5kg` は全体を回転させます。
- 正立させる数字と記号の送り幅は1文字分です。`,` と `.` は半文字分とし、句読点と同じように右上へ置きます。
- 対象は半角の文字と、`£`、`€`、`°`、`×`、`–`、`−`、`’` などの記号です。`²`、`½`、`§` が付いた数字は全体を回転させます。
- `≥`、`√`、`→` など、上に挙げていない記号は範囲の区切りになります。`≥100` では `≥` だけが回転し、`100` は正立します。
- 太字などの書式が途中で変わる場合は、前後を別々に判定します。たとえば `10` だけが太字の `10%` では、`%` が回転します。

行分割の処理はハイフンの後で語を分けます。
`COVID-19` をここで分けると `19` だけが正立します。そのため縦書きでは、分けた一方が数字だけになる場合、英字を含む範囲をハイフンの後で分けません。`2026-12-26` のような数字はハイフンの後で改行できます。
1行に入らない長い語をハイフン以外の位置で分けるときも、数字だけが分かれる位置は、ほかに分けられる位置がない場合に限って使います。数字の途中で分ける場合は、範囲を示す記号と紛らわしいため、行末にハイフンを付けません。

`!?` や `!!` のように、半角の感嘆符と疑問符が2つだけ続く場合も、同じように1文字分の枠に並べます。

本が CSS の `text-combine-upright: all` で縦中横を指定している場合は、その指定に従います。

- 対象は、半角の英数字と記号だけからなる4文字以内の語です。`100` や `A4` も横に並びます。5文字以上の語は、文字が小さくなりすぎるため縦中横にせず、指定がない場合と同じ規則で表示します。
- 幅が1文字分の1.25倍を超える場合は、1.25倍に収まるまで全体を縮小します。1文字分に収めないのは、3桁の数字が読みにくくなるためです。はみ出した部分は、行間に入ります。
- 旧名の `text-combine` と `text-combine-horizontal`、`-webkit-` や `-epub-` の付いた名前も、同じ指定として扱います。旧名で使われる値 `horizontal` は `all` と同じです。
- `none` は CSS による指定だけを取り消します。半角数字の自動の縦中横と正立はそのまま適用します。`digits` は無視します。

縦中横を指定した語は、途中で行を分けません。辞書の検索や文字の選択では、元の文字列として扱います。

### 正立文字の位置

1文字分の枠（em ボックス）はベースラインの上に88%、下に12%とします。
したがって、枠の中央はベースラインより38%上にあります。
正立文字は、行の幅方向ではこの中央にそろえ、行の進む方向では枠の先頭から88%の位置に文字のベースラインを置きます。
英文のベースラインは通常の横書きと同じなので、正立文字と英文が混在しても行の中心がほぼそろいます。

### 句読点

横書き用の `、。，．` は枠の左下にあるため、縦書きでは右上に移動します。
移動量を固定せず、字面の左右の余白と上下の余白をそれぞれ入れ替えます。

- 右への移動量: `字幅 - (2 × 左の余白 + 字面の幅)`。数字の間の半角の `,` と `.` では、`字幅` を `(字幅 + 1文字分) ÷ 2` に置き換え、数字の右端にそろえる
- 上への移動量: 枠の上下の中央を基準に、字面を上下対称の位置へ移す量

この計算では、句読点が枠の中央にある書体（繁体字中国語の書体など）では移動量がほぼ0になり、中央の位置が保たれます。

### 小書き仮名

`っ`、`ゃ`、`ュ`、`ヶ`、アイヌ語用の `ㇰ` などは、文字サイズの11%だけ右へ、10%だけ上へ移動します。
この値は [crosspoint-jp](https://github.com/zrn-ns/crosspoint-jp) から採用しました。同プロジェクトが7書体の縦書き用字形と通常の字形の位置の差を測って求めた平均値です。
移動するのは描画位置だけなので、送り幅と行分割には影響しません。

## 行と段落

### 禁則処理

行分割は CrossPoint 公式の処理を使い、行頭・行末に置けない文字の表を [日本語組版処理の要件](https://www.w3.org/TR/jlreq/) などに沿って補いました。横書きの本にも適用されます。

- 行頭禁則に追加した主な文字: `ー`、小書き仮名、`・`、`々`、`ゝ`、`〜`、`‼`、`℃`、`％`、半角の `｡､･`
- 行末禁則に追加した主な文字: `〝`、`￥`、`$`、`№`、`〒`

禁則に該当する場合は、その位置で行を分けず、前の文字とともに次の行へ送ります。
句読点を行の外にはみ出させる「ぶら下げ」と、連続する約物の間隔を詰める処理は行いません。
`……` や `――` は途中で分割しません。
両端揃えで余った空きは、通常の横書きと同じように文字の間へ均等に配分します。

### 字下げ

段落が全角スペースで始まる場合は、字下げの設定を適用しません。適用すると、2文字分下がってしまうためです。横書きの本にも適用されます。

### フリガナ

フリガナは親文字の半分の大きさで行の右側に置きます。
横書きで親文字の上に置いたものが、回転によって右側に移ります。
親文字との位置合わせ、長いフリガナのはみ出しの処理、フリガナの途中で行を分けない処理は、CrossPoint 公式と同じです。
フリガナの文字にも、正立、小書き仮名の移動、`ー` の回転を適用します。
フリガナがある行だけ行の幅が広がるため、行の間隔が一定にならない場合があります。

### 圏点（傍点）

CSS の `text-emphasis` と `text-emphasis-style` で指定された圏点を、対象の文字の右側に付けます。
圏点の付く文字を1文字ずつ分け、圏点をその文字のフリガナとして組むため、専用の描画処理はありません。

- 使用できる形は、ゴマ、小さい丸、丸、二重丸、三角（それぞれ黒と白）と、引用符で囲んだ文字の先頭の1文字です。`filled` または `open` だけを指定した場合はゴマにします。
- `open dot` は `open circle` と同じ `○` で表示します。引用符の中が `"\25CF"` のようなエスケープや、U+FFFF より後の文字の場合は、ゴマにします。
- 句読点、括弧、空白、半角文字と、`※` や `★` などの記号には付けません。`％` や `〒` など、正立する全角記号には付けます。行とともに回転する文字のうち、`ー` には付け、`〜`、`：`、`＝` などには付けません。
- フリガナのある文字では、フリガナを優先し、圏点を付けません。
- `text-emphasis-position` と色の指定は無視します。`-webkit-` や `-epub-` の付いた名前にも対応します。

圏点のある行は、フリガナのある行と同じように幅が広がります。
圏点の文字がフォントに含まれていない場合は、代わりの記号が表示されます。

### 傍線と取り消し線

横書きの下線を回転すると行の左側に付くため、縦書きでは枠の右端のすぐ外側に移します。
縦書きの本では、右側の傍線を `text-decoration: overline` で指定することがあります。これも同じ位置に引きます。下線と上線を同時に指定しても、線は1本です。
取り消し線は枠の中央に引きます。

## CSS、画像、表

### 余白と罫線の辺

CSS の `margin-top` や `border-left` は画面上の辺を指します。
縦書きを前提に作られた本では、組版の前に、指定された辺を回転後の座標系に合わせて入れ替えます。

| CSS の辺 | 縦書きでの意味 | 組版時に使う辺 |
| --- | --- | --- |
| 上 | 行の先頭 | 左 |
| 右 | 前の段落の側 | 上 |
| 下 | 行の末尾 | 右 |
| 左 | 次の段落の側 | 下 |

横書き用の本を `Vertical` で強制的に縦書きにした場合は、入れ替えません。
横書き用の CSS では `margin-top` が前の段落との間隔を表すことが多いためです。
両者は前述の `Auto` の条件を満たすかどうかで区別します。

### 画像

画像は正立させます。
組版時には画像の幅と高さ、CSS の `width` と `height` を入れ替えて必要な領域を求め、描画時だけ座標の回転を解除します。

フォントにない漢字を小さな画像で表す「外字」は、段落を分けずに行の中へ置きます。
対象は、行の幅方向が1.5文字分以内、行の進む方向が4文字分以内の画像です。これより大きい画像は、独立した段落として配置します。
大きさは、CSS の `width` と `height`、画像の画素数の順に判断します。HTML の `width` 属性と `height` 属性は参照しません。CSS で大きさを指定していない高解像度の外字は、独立した段落になります。
行の幅方向が1文字分を超える画像は、縦横比を保って1文字分まで縮小します。

行の中に置く画像は、次の手順で配置します。

1. 画像の長さに合わせて、1～4個の全角スペースを、途中で分割できない1つの語として本文に入れます。行分割と行揃えには、この語の幅が使われます。
2. ページの内容が決まった時点で、その語の位置を調べ、枠の中央に画像を重ねます。

メモリーの使用量を抑えるため、ページが決まるのを待つ画像は64個までとし、超えた分は独立した段落にします。

### 表とリスト

表は全体が回転します。行は右から左へ、同じ行のセルは上から下へ並びます。
水平線 `<hr>` は縦の線になります。
番号付きリストの `1.` は番号を正立させ（2桁までは縦中横）、ピリオドを番号の右下に置きます。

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
左右の側面、または画面の下の左右にボタンがある端末では、ページの進む向きと合わせたほうが自然な場合があるため、設定で選べるようにしました。
設定の名前は `Reverse in Vertical Books` で、`Settings > Controls` の `Side buttons` と `Front buttons` に別々にあります。初期値はどちらもオフです。

- `Front buttons` の設定は、タッチ操作に対応していない端末だけに表示します。
- `Side buttons` の `Layout (reader only)` で両方のボタンを同じ方向に割り当てている場合、側面のボタンの設定は動作に影響しません。

リンクの位置は組版の完了時に画面の座標へ変換して保存します。これにより、タップの判定では座標の変換を意識する必要がなくなります。

## 組版結果の保存

CrossPoint は組版の結果をファイルに保存して再利用します。縦書きでは次の項目を追加しました。

| ファイル | 追加した項目 | 用途 |
| --- | --- | --- |
| `book.bin` | `pageProgressionRtl`（`bool`、メタデータの文字列の後） | `Auto` の判定 |
| `section.bin` のヘッダー | `writingMode`（`u8`） | 設定が変わったときの再組版 |
| `section.bin` の各ページの先頭 | `verticalWidth`（`u16`、0 は横書き） | ページの向きと回転の基準 |
| `css_rules.cache` の各スタイル（`textTransform` の後） | `textCombine`（`u8`、0 は `none`、1 は `all`、2 は指定なし）、`emphasisMark`（`u16`、0 は指定なし、1 は `none`、ほかは圏点の文字） | 縦中横と圏点の指定 |

既存の項目にも、次の変更があります。

- `css_rules.cache` の `textDecoration` に、上線を表すフラグ `0x04` を追加しました。
- `section.bin` では、CSS の指定で縦中横にした語に、描画用の文字列を元の文字列とは別に保存します。この文字列は、先頭に `0x01` を付けて通常の語と区別します。

ページ自体に向きを記録しているため、描画時に設定や本の情報を参照する必要はありません。
版番号は CrossPoint 公式と重ならないように離れた値から始めています。

## 参考にした部分と独自に決めた部分

縦書きの機能の内容は [zrn-ns/crosspoint-jp](https://github.com/zrn-ns/crosspoint-jp) を参考にしています。
同プロジェクトは MIT License で公開されています（Copyright (c) 2025 Dave Allie、Copyright (c) 2025 aBER）。
組版と描画のコードは移植せず、新しく実装しました。
次の表は同プロジェクトのコミット `e38baecc` との比較です。

| 項目 | crosspoint-jp | このフォーク |
| --- | --- | --- |
| 設定の3択、右から左へ伸びる進捗バー | あり | 同じ仕様 |
| 自動判定 | OPF の方向と言語コード | 同じ条件。`ja-JP` のような言語コードにも対応 |
| 1～2桁の数字の縦中横 | あり | 基本は同じ仕様。`5G`、`°C`、`!?` などの2文字と CSS の指定にも対応 |
| 3桁以上の数字と、`10-20` や `25°C` のように記号の付く数字 | 全体を回転 | 正立 |
| 小書き仮名の移動 | 右11%、上10% | 同じ値 |
| 全角スペースによる字下げの調整 | あり | 同じ仕様 |
| 組版 | 縦書き専用の列の組版 | 横書きの組版を回転 |
| 約物の字形 | フォントに縦書き用字形があれば使用 | 通常の字形を回転または移動 |
| 字間 | 縦書き専用の設定 | 横書きと共通の設定 |
| 書体、行間などの設定 | 縦書きと横書きで別 | 共通 |
| ページ送りボタン | 縦書きでは常に前後が逆 | 設定で選択。初期値は横書きと同じ |

## 採用しなかった方式

- 縦書き専用の組版処理: 字間や行の組み方を縦書きに合わせて細かく調整できます。一方で、フリガナ、表、行分割などを横書きとは別に実装し、CrossPoint 公式の更新のたびに両方を保守する必要があります。このフォークは CrossPoint 公式の更新を取り込みやすいことを優先しました。
- フォントの縦書き用字形（OpenType の `vert`）: 約物の形と位置は最も正確になります。ただし、CrossPoint 公式のフォント形式には縦書き用字形が含まれないため、フォント形式の拡張と、利用者によるフォントの再作成が必要です。
- 縦書き専用の設定: 文字サイズや行間を縦書きだけ変えられます。一方で設定項目が大幅に増えるため、共通にしました。

## 既知の制限

- `ー` や `〜` は通常の字形を回転するため、明朝体などでは、縦書き用字形とは線の形が異なる場合があります。
- 英字の単位が付いた `10km` や `5kg` などの数字は、本に縦中横の指定がなければ横に倒して表示します。
- 桁数の多い数字は1字ずつ縦に並べるため長くなります。列の多い表のように場所が足りない所では、数字をハイフンなしで分けます。分けた部分が2桁になると縦中横になるため、`2026` が `20` と `26` に見える場合があります。
- 半角片仮名、矢印、数字と組み合わせていない `×`、`÷`、`±`、一部の絵文字も横に倒して表示します。`→` は下向きに見えます。
- アラビア文字やインド系文字など、字形の合成が必要な文字は、横に倒して表示します。
- 割注には対応していません。
- 圏点、傍線の `overline`、CSS による縦中横、行の中の外字画像は、縦書きだけで使えます。横書きでは、CrossPoint 公式と同じように、圏点、上線、縦中横の指定を無視し、画像を独立した段落として配置します。
- CSS の `writing-mode` と `text-orientation` は参照しません。
- 約物のぶら下げ、連続する約物の詰め、和文と英文の間の空きの調整は行いません。
- 縦書きではドロップキャップと Focus Reading を使いません。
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

- `8月26日`、`2026年`、`10-20`、`25°C`、`5G`、`COVID-19`、`!?` が混在する文
- 句読点やフリガナを含む圏点、行をまたぐ傍線
- 段落の先頭、行末、改ページの前後にある外字画像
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
| `CssParser.cpp`、`CssStyle.h` | 圏点、上線、縦中横の指定の読み取り |
| `ChapterHtmlSlimParser` の `addEmphasizedWord()`、`addInlineImage()`、`placeInlineImages()` | 圏点と行の中の画像の配置 |
| `ParsedText::combinedForm()` | CSS による縦中横 |
| `ParsedText::setVertical()`、`keepDigitsInWords()` | 英字を含む語から数字だけが分かれるのを防ぐ処理 |
| `ClipSelectionActivity`、`EpubReaderUtils::linkAtPoint()` | 文字の選択とリンクのタップ |
| `EpubReaderActivity::loop()`、`BaseTheme::drawStatusBar()` | タッチによるページ送りと進捗バーの向き |
| `ReaderUtils::detectPageTurn()` | ページ送りボタンの向き |
| `test/vertical_text/VerticalTextTest.cpp`、`test/test_vertical_page_turn.py` | 縦書きの自動テスト |
| `CssParserTest.cpp`、`ContentOpfParserTest.cpp`、`BookMetadataCacheTest.cpp`、`test/test_clipping_selection_text.py` | 既存の自動テストへの追加（CSS、OPF、`book.bin`、文字の選択） |

---

# Vertical writing: specification and implementation

[日本語](#縦書きの仕様と実装方法)

This document describes how vertical writing (tategaki) behaves in this fork, why it behaves that way, and how it is implemented.
It is written for developers who want to add vertical writing to CrossPoint or to another e-reader on their own.
Usage and flashing instructions are in [vertical-writing.md](vertical-writing.md) (in Japanese).

The content follows the code of this fork, which is based on the official CrossPoint v2.1.0.
The output was checked by running the rendering code on a computer.
On a real BOOX Picco, the overall appearance, furigana, emphasis marks, side lines, tate-chu-yoko from CSS, and images in a line have been checked. No other device has been tested.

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
Excluding tests and documents, the change adds about 1,280 lines and removes about 100. This includes text selection, settings, and page turning.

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
| Tate-chu-yoko (horizontal in vertical) | One or two halfwidth digits, one digit and one capital letter such as `5G`, `°C` and `°F` after a number, and `!?`, `!!`, `??`, `?!`. Up to four halfwidth characters that the CSS of the book combines |
| Upright one by one | Halfwidth numbers of three or more digits, decimals, numbers with digit separators, and the halfwidth signs that go with digits, such as `%`, `£`, `×`, and `/` |
| Rotated with the line | Latin text and the digits in it, brackets, `-`, `:`, `ー`, `—`, `―`, `…`, `‥`, `〜`, `～`, `：`, `＝`, `＜`, `＞`, `－`, quotation marks, and anything not covered above |

The advance of symbols is fixed because their width differs between typefaces, which would make the spacing in a line uneven.
The exact ranges are in `isFullWidth()`, `rotatesWithLine()`, `isUprightSymbol()`, and `isUprightSign()` in `VerticalText.h`.
The table was made for this fork and centers on characters found in Japanese books. If you need complete coverage, consider the `Vertical_Orientation` property of [UAX #50](https://www.unicode.org/reports/tr50/).

### Halfwidth digits and tate-chu-yoko

Each stretch of halfwidth characters is examined as a whole. If it consists only of digits and signs, it is set upright.
If it contains letters, as words, URLs, and model numbers do, the whole stretch is rotated, including its digits. `5G`, `25°C`, and similar forms are exceptions.

| Example | Result |
| --- | --- |
| `8月26日`, `5G` | One or two digits, or one digit and one capital letter, are set horizontally in a one-em cell (tate-chu-yoko) |
| `2026年`, `10,000`, `3.5` | Three or more digits, and numbers with `,` or `.` between digits, are stacked one by one |
| `10-20`, `2026-12-26`, `12:30`, `(10)` | The digits follow the rules above. The hyphen, colon, and brackets are rotated, so the hyphen becomes a vertical line |
| `10%`, `£20`, `5×3`, `1/2` | The signs are also set upright, one by one |
| `25°C` | `25` and `°C` are each tate-chu-yoko |
| `COVID-19`, `iPhone15`, `1990’s`, `A4`, `10km`, `https://example.com/2026/` | The whole stretch is rotated |

- The only letters allowed are one capital after a single digit, and `C` or `F` after `°`. `15G`, `3.5G`, and `5kg` are rotated as a whole.
- Upright digits and signs advance by one em. `,` and `.` advance by half an em and sit at the upper right, like Japanese punctuation.
- A stretch covers halfwidth characters and signs such as `£`, `€`, `°`, `×`, `–`, `−`, and `’`. Numbers with `²`, `½`, or `§` are rotated as a whole.
- Other signs, such as `≥`, `√`, and `→`, end the stretch. In `≥100`, only the `≥` is rotated and `100` stands upright.
- Where the formatting changes, for example to bold, each side is judged on its own. If only the `10` in `10%` is bold, the `%` is rotated.

The line breaking code splits words after hyphens.
Splitting `COVID-19` would leave the `19` upright. In vertical text, a stretch with letters is therefore not split after a hyphen if one of the parts would be only a number. Numbers such as `2026-12-26` can still be broken after their hyphens.
When a word is too long for a line and has to be split elsewhere, a break that would leave a number on its own is used only if no other break fits. A number that is split takes no hyphen at the end of the line, because the hyphen would look like a range.

Two halfwidth exclamation or question marks on their own, such as `!?` and `!!`, are set in a one-em cell in the same way.

If the book asks for tate-chu-yoko with the CSS `text-combine-upright: all`, that is followed.

- It applies to words of up to four characters made only of halfwidth letters, digits, and symbols, such as `100` and `A4`. Longer words would become too small, so the request is ignored and the ordinary rules apply.
- Text wider than 1.25 em is scaled down as a whole to 1.25 em. It is not reduced to 1 em because three digits would be hard to read. The excess extends into the space between lines.
- The older names `text-combine` and `text-combine-horizontal`, and names with `-webkit-` or `-epub-`, are treated the same. The old value `horizontal` means `all`.
- `none` only cancels the CSS request. Halfwidth digits are still combined or set upright automatically. `digits` is ignored.

A combined word is never split between lines. Dictionary lookup and text selection use the original characters.

### Position of upright characters

The em box extends 88% of an em above the baseline and 12% below it, so its middle is 38% above the baseline.
Across the line, upright characters are centered on this middle. Along the line, the baseline of the character is placed 88% of an em from the start of its cell.
Latin text keeps its ordinary baseline, so upright and rotated text stay roughly centered on the same line.

### Punctuation

In horizontal glyphs, `、。，．` sit at the lower left of the em box. In vertical text they move to the upper right.
Instead of a fixed offset, the left and right margins of the ink are exchanged, and so are the top and bottom margins.

- Offset to the right: `advance - (2 × left margin + ink width)`. For the halfwidth `,` and `.` in numbers, `advance` is replaced by `(advance + em) / 2`, which places them beside the right edge of the digits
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

### Emphasis marks

Marks requested with the CSS `text-emphasis` and `text-emphasis-style` are placed on the right of each character.
Each marked character becomes a word of its own, with the mark as its furigana, so there is no separate drawing code.

- The available shapes are sesame, dot, circle, double circle, and triangle, each filled or open, and the first character of a string in quotation marks. `filled` or `open` on its own selects sesame.
- `open dot` uses the same `○` as `open circle`. Escapes such as `"\25CF"` and characters above U+FFFF become sesame.
- Punctuation, brackets, spaces, halfwidth characters, and symbols such as `※` and `★` get no mark. Upright fullwidth symbols such as `％` and `〒` do. Among the characters that rotate with the line, `ー` gets a mark, but `〜`, `：`, `＝`, and similar ones do not.
- Characters with furigana keep the furigana and get no mark.
- `text-emphasis-position` and the color are ignored. Names with `-webkit-` or `-epub-` also work.

Lines with emphasis marks become wider, in the same way as lines with furigana.
If the font does not contain the mark, a replacement symbol is shown.

### Underline and strikethrough

A rotated underline would end up on the left of the line, so in vertical text it is moved to just outside the right edge of the em box.
Vertical books may ask for a line on the right with `text-decoration: overline`. It is drawn in the same place. Asking for both still draws one line.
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

Small images that stand for characters missing from fonts (gaiji) are placed in the line without splitting the paragraph.
This applies to images of up to 1.5 em across the line and 4 em along it. Larger images are placed as separate paragraphs.
The size is taken from the CSS `width` and `height` first, then from the pixels of the image. The HTML `width` and `height` attributes are not read. A high-resolution gaiji without a CSS size therefore becomes a separate paragraph.
An image larger than 1 em across the line is scaled down to 1 em, keeping its proportions.

An image in a line is placed as follows.

1. One to four ideographic spaces, depending on the length of the image, are added to the text as one word that cannot be split. Line breaking and alignment use the width of this word.
2. When the content of the page is settled, the position of the word is looked up and the image is centered over it.

To limit memory use, up to 64 images can wait for their page. Any more become separate paragraphs.

### Tables and lists

Tables are rotated as a whole. Rows run from right to left, and the cells of a row from top to bottom.
A horizontal rule (`<hr>`) becomes a vertical line.
In ordered lists, the number in a marker such as `1.` is upright (tate-chu-yoko up to two digits), and the period sits at its lower right.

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
The setting is named `Reverse in Vertical Books`. It appears separately under `Side buttons` and `Front buttons` in `Settings > Controls`, and both are off by default.

- The one under `Front buttons` is shown only on devices without touch.
- The one under `Side buttons` has no effect when `Layout (reader only)` assigns the same direction to both buttons.

Link positions are converted to screen coordinates when layout finishes, and saved that way. Tap handling therefore does not need to convert them.

## Stored layout

CrossPoint saves layout results to files and reuses them. Vertical writing adds these fields.

| File | Added field | Purpose |
| --- | --- | --- |
| `book.bin` | `pageProgressionRtl` (`bool`, after the metadata strings) | Decision for `Auto` |
| `section.bin` header | `writingMode` (`u8`) | New layout when the setting changes |
| Start of each page in `section.bin` | `verticalWidth` (`u16`, 0 for horizontal) | Direction of the page and origin of the rotation |
| Each style in `css_rules.cache`, after `textTransform` | `textCombine` (`u8`: 0 `none`, 1 `all`, 2 not declared), `emphasisMark` (`u16`: 0 not declared, 1 `none`, otherwise the mark character) | Tate-chu-yoko and emphasis marks |

Two existing fields also changed.

- In `textDecoration` in `css_rules.cache`, the new flag `0x04` means overline.
- In `section.bin`, a word that CSS sets as tate-chu-yoko has a separate string for drawing, stored in addition to its original text. This string starts with `0x01`, which sets it apart from ordinary words.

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
| Tate-chu-yoko for one or two digits | Yes | Mostly the same. Also supports pairs such as `5G`, `°C`, and `!?`, and the CSS property |
| Numbers of three or more digits, and numbers with signs such as `10-20` and `25°C` | Rotated as a whole | Upright |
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
- Numbers with units in Latin letters, such as `10km` and `5kg`, are drawn sideways unless the book marks them as tate-chu-yoko.
- Long numbers take up a lot of space because their digits are stacked. Where space is short, as in tables with many columns, a number is divided without a hyphen. A part of two digits becomes tate-chu-yoko, so `2026` can look like `20` and `26`.
- Halfwidth katakana, arrows, `×`, `÷`, and `±` that are not next to digits, and some emoji are also drawn sideways. `→` appears to point down.
- Scripts that need glyph shaping, such as Arabic and Indic scripts, are drawn sideways.
- Warichu (inline notes in two lines) is not supported.
- Emphasis marks, `overline`, tate-chu-yoko from CSS, and images in a line work only in vertical text. In horizontal text, as in the official CrossPoint, the first three are ignored and images are placed as separate paragraphs.
- The CSS properties `writing-mode` and `text-orientation` are not read.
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

- Sentences that mix `8月26日`, `2026年`, `10-20`, `25°C`, `5G`, `COVID-19`, and `!?`
- Emphasis marks on text with punctuation and furigana, and side lines that continue on the next line
- Gaiji images at the start of a paragraph, at the end of a line, and around a page break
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
| `CssParser.cpp`, `CssStyle.h` | Reading emphasis marks, overline, and tate-chu-yoko |
| `addEmphasizedWord()`, `addInlineImage()`, `placeInlineImages()` in `ChapterHtmlSlimParser` | Placing emphasis marks and images in a line |
| `ParsedText::combinedForm()` | Tate-chu-yoko from CSS |
| `ParsedText::setVertical()`, `keepDigitsInWords()` | Keeping numbers from being split off words with letters |
| `ClipSelectionActivity`, `EpubReaderUtils::linkAtPoint()` | Text selection and link taps |
| `EpubReaderActivity::loop()`, `BaseTheme::drawStatusBar()` | Direction of touch page turning and the progress bar |
| `ReaderUtils::detectPageTurn()` | Direction of the page-turn buttons |
| `test/vertical_text/VerticalTextTest.cpp`, `test/test_vertical_page_turn.py` | Automated tests for vertical writing |
| `CssParserTest.cpp`, `ContentOpfParserTest.cpp`, `BookMetadataCacheTest.cpp`, `test/test_clipping_selection_text.py` | Additions to existing automated tests (CSS, OPF, `book.bin`, and text selection) |
