# 縦書き（このフォークの独自機能）

本家 [crosspoint-reader](https://github.com/crosspoint-reader/crosspoint-reader) に、日本語の縦書き表示を追加したものです。
機能の内容は [crosspoint-jp](https://github.com/zrn-ns/crosspoint-jp)（MIT、Copyright (c) 2025 Dave Allie）の縦書きを参考にしています。

## 使い方

`Settings > Reader > Writing Mode` で選びます。

- **Auto**（初期値）: 右から左へページを進める日本語・中国語の本（OPF の `page-progression-direction="rtl"`）を縦書きにします。
- **Horizontal** / **Vertical**: すべての本を横書き、または縦書きにします。

縦書きの本では、画面の左側のタップと、左から右へのスワイプが「次のページ」になります。
進捗バーは右から左へ伸びます。

ページ送りボタンの向きは、初期設定では横書きの本と同じです。
縦書きの本だけ前後を入れ替えるには、`Settings > Controls` の次の項目で `Reverse in Vertical Books` をオンにします。

- `Side buttons`: 側面のボタン（Picco では音量ボタン）。左右の側面にボタンがある Xteink X3、X4 Pro、X4C などに向いています。
- `Front buttons`: 画面下の左右のボタン。タッチ操作に対応していない Xteink X3、X4、X4C などで表示されます。

`Side buttons` の `Layout (reader only)` で両方のボタンを同じ方向に割り当てている場合、側面のボタンの向きは変わりません。
傾きによるページ送りの向きは、`Tilt Page Turn` の `Inverted` で変更します。

## Picco への書き込み

本家のサイトの書き込みページは Picco に対応しており、このフォークの bin ファイルも書き込めます。
アプリの領域（`0xE0000` から始まる `ota_0`）だけを書き換え、ブートローダー、パーティションテーブル、純正の復旧領域は変更しません。
純正のアプリは同じ領域にあるため、上書きされます。

### 用意するもの

- パソコン版の Chrome または Edge と、データ通信に対応した USB ケーブル
- `firmware` ブランチの [firmware-picco-tategaki.bin](https://github.com/callie-yukari/crosspoint-tategaki-for-boox-picco/blob/firmware/firmware-picco-tategaki.bin)

自分でビルドする場合だけ、`pio run -e picco` を実行し、`.pio/build/picco/firmware.bin` を使います。
同じ場所にできる `firmware.factory.bin` は、アプリ以外の領域も含むため使いません。

### 書き込みモードにする方法

純正ファームウェアが動いている場合は、Picco を USB で接続し、電源ボタンと音量＋ボタンを同時に10秒以上押します。
CrossPoint がすでに動いている場合、この操作は不要です。

### 純正ファームウェアのバックアップ（任意）

純正に戻す可能性がある場合は、最初の書き込みの前に行います。本家のサイトに Picco の純正ファームウェアはありません。

1. Picco を書き込みモードにします。
2. <https://crosspointreader.com/debug> の `Back up full flash` で `Save full flash` を押し、端末を選びます。約25分かかります。
3. 保存された `flash.bin` が 16,777,216 バイトであることを確認します。Wi-Fi の設定などを含む可能性があるため、公開しないでください。

同じページの復元機能 `Restore full flash` の選択肢に、Picco はありません（2026年12月時点）。

### 書き込み

1. <https://crosspointreader.com/install> を開き、`BOOX`、`BOOX Picco` の順に選びます。
2. `Advanced options` を開き、`Custom .bin` を選びます。
3. Picco を USB で接続し、必要であれば書き込みモードにします。
4. 用意した bin ファイルを指定して `Flash` を押します。ブラウザの一覧から端末を選び、接続します。
5. `Installation complete` と表示されるまで、ケーブルを抜かずに待ちます。
6. 電源ボタンを長押しして再起動します。

端末が一覧に出ない場合は、書き込みモードの操作をやり直し、別のケーブルや USB ポートも試してください。

### タッチ操作が効かない場合

新しい Picco の一部はタッチ用の部品が異なり、本家 v2.1.0 とこのフォークではタッチ操作が動きません（[Issue #4947](https://github.com/crosspoint-reader/crosspoint-reader/issues/4947)）。

## 仕組み

縦書き専用の組版処理はありません。画面の幅と高さを入れ替えて本家の横書きの組版を行い、描画時に座標を右へ 90 度回転します。
行分割、ルビ、表、罫線、括弧、長音記号、英文は、本家の処理をそのまま使います。
次のものだけは、回転した座標の中で正立させます。

- 漢字、仮名、全角英数字、`※` や `①` などの全角幅の記号
- 1～2桁の半角数字（縦中横）
- 句読点（字面の右上へ移動）と小書き仮名（右上へ少し移動）
- 画像

| ファイル | 内容 |
| --- | --- |
| `lib/GfxRenderer/VerticalText.h`（新規） | 文字の分類、画面と回転後の座標の変換 |
| `lib/Epub/Epub/VerticalLayout.h`（新規） | 自動判定、CSS の辺の入れ替え、リンク座標の変換 |
| `GfxRenderer::setVerticalMode()`、`drawVerticalText()` | 座標の回転と正立文字の描画 |
| `Page.h` の `VerticalPageScope` | ページ描画時の切り替え |
| `ChapterHtmlSlimParser::enableVertical()` | 組版領域の縦横の入れ替え |
| `Section.cpp` | 縦書きの判定結果をパーサーへ渡す処理、キャッシュの版番号 |
| `TextBlock::render()` | 傍線と取り消し線の位置 |
| `ClipSelectionActivity`、`EpubReaderUtils::linkAtPoint()` | 文字の選択とリンクのタップ |
| `EpubReaderActivity::loop()`、`BaseTheme::drawStatusBar()` | タッチによるページ送りと進捗バーの向き |
| `ReaderUtils::detectPageTurn()` | ページ送りボタンの向き |

縦書き以外の変更は次の2点です。横書きにも適用されます。

- 行頭・行末禁則の対象に、長音記号、小書き仮名、中黒などを追加
- 段落が全角スペースで始まる場合は、字下げの設定を加えない

## 本家の更新を取り込むとき

1. 本家を `upstream` として登録し、`git fetch upstream --tags` を実行します。
2. 作業用ブランチで、取り込みたいタグを `git merge` します。
3. `SECTION_FILE_VERSION` と `BOOK_CACHE_VERSION` が競合した場合は、このフォークの値より1つ大きい値にします。
   本家と番号が重ならないように、それぞれ 120 と 112 から始めています。
4. `cmake -S test -B build/test && cmake --build build/test && ctest --test-dir build/test` と `pio run -e picco` を実行します。

## 制限

- `Writing Mode` は、本を開いた画面の文字設定パネルからは変更できません。
- 半角の `!?` や3桁以上の半角数字は、横に倒して表示します。
- アラビア文字やインド系文字など、字形の合成が必要な文字は、横に倒して表示します。
- 縦書きでは、ドロップキャップと Focus Reading を使いません。

## `section.bin` と `book.bin` の追加項目

- `section.bin`: ヘッダーに `writingMode`、各ページの先頭に `verticalWidth`（`u16`、0 は横書き）を追加
- `book.bin`: メタデータの文字列の後に `pageProgressionRtl`（`bool`）を追加
