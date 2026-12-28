# 縦書き（このフォークの独自機能）

CrossPoint 公式の [crosspoint-reader](https://github.com/crosspoint-reader/crosspoint-reader) に、日本語の縦書き表示を追加したものです。
機能の内容は [crosspoint-jp](https://github.com/zrn-ns/crosspoint-jp)（MIT、Copyright (c) 2025 Dave Allie、Copyright (c) 2025 aBER）の縦書きを参考にしています。

## 使い方

`Settings > Reader > Writing Mode` で選びます。

- **Auto**（初期値）: 右から左へページを進める日本語・中国語の本（OPF の `page-progression-direction="rtl"`）を縦書きにします。
- **Horizontal** / **Vertical**: すべての本を横書き、または縦書きにします。

縦書きの本では、画面の左側のタップと、左から右へのスワイプが「次のページ」になります。
初期設定で使えるのはスワイプだけです。タップでもページを送るには、`Settings > Controls > Taps and gestures` の `Next Page` と `Previous Page` を `Tap & Swipe` にします。
進捗バーは右から左へ伸びます。

ページ送りボタンの向きは、初期設定では横書きの本と同じです。
縦書きの本だけ前後を入れ替えるには、`Settings > Controls` の次の項目で `Reverse in Vertical Books` をオンにします。

- `Side buttons`: 側面のボタン（Picco では音量ボタン）。左右の側面にボタンがある Xteink X3、X4 Pro、X4C などに向いています。
- `Front buttons`: 画面下の左右のボタン。タッチ操作に対応していない Xteink X3、X4、X4C などで表示されます。

`Side buttons` の `Layout (reader only)` で両方のボタンを同じ方向に割り当てている場合、側面のボタンの向きは変わりません。
傾きによるページ送りの向きは `Tilt Page Turn` の `Inverted` で変更します。

## Picco への書き込み

CrossPoint 公式のサイトの書き込みページは Picco に対応しており、このフォークの bin ファイルも書き込めます。
アプリの領域（`0xE0000` から始まる `ota_0`）だけを書き換え、ブートローダー、パーティションテーブル、純正の復旧領域は変更しません。
純正のアプリは同じ領域にあるため、上書きされます。
純正に戻すときは、[Picco の公式サイト](https://www.booxtiles.com/firmware)から公式ファームウェアを書き込みます。

### 用意するもの

- パソコン版の Chrome または Edge と、データ通信に対応した USB ケーブル
- [リリース](https://github.com/callie-yukari/crosspoint-tategaki-for-boox-picco/releases)に添付した `crosspoint-<版>-picco.bin`

自分でビルドする場合だけ、`pio run -e picco` を実行し、`.pio/build/picco/firmware.bin` を使います。
同じ場所にできる `firmware.factory.bin` は、アプリ以外の領域も含むため使いません。

### 書き込みモードにする方法

純正ファームウェアが動いている場合は、Picco を USB で接続し、電源ボタンと音量＋ボタンを同時に10秒以上押します。
CrossPoint がすでに動いている場合、この操作は不要です。

### 純正ファームウェアのバックアップ（任意）

純正ファームウェアは Picco の公式サイトから入手できるため、純正に戻すだけであればバックアップは不要です。
端末の現在の内容をそのまま残しておきたい場合は、最初の書き込みの前に次の手順でバックアップを取ります。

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

### タッチ操作ができない場合

新しい Picco の一部はタッチ用の部品が異なり、CrossPoint 公式 v2.1.0 とこのフォークではタッチ操作ができません（[Issue #4947](https://github.com/crosspoint-reader/crosspoint-reader/issues/4947)）。

## 実機で表示を確認するとき

[test/epubs/vertical-writing-check.epub](../test/epubs/vertical-writing-check.epub) は、縦書きの表示と操作を実機で確認するための本です。
項目ごとに、見本と正しい表示の説明が並んでいます。最後に、長い文章の例として泉鏡花の小説「高野聖」の全文があります。

1. 日本語フォントを端末に入れ、`Settings > Reader > Text Settings` の `Font` で選びます。
2. EPUB を端末に転送して開き、最初のページの説明を読みます。
3. 項目を順に見て、表示が説明と違う場合は、項目の番号、端末の機種、ファームウェアの版を控えます。

表示の仕様を変えたときは、`scripts/generate_vertical_check_epub.py` の見本と説明を直し、`python3 scripts/generate_vertical_check_epub.py` で作り直します（Pillow が必要です）。
「高野聖」の本文は、今ある EPUB からそのまま引き継がれます。

## 仕様と仕組み

縦書きの仕様、実装方法、変更したファイルは [vertical-writing-spec.md](vertical-writing-spec.md) にあります（日本語と英語）。

## CrossPoint 公式の更新を取り込むとき

1. CrossPoint 公式のリポジトリを `upstream` として登録し、`git fetch upstream --tags` を実行します。
2. 作業用ブランチで、取り込みたいタグを `git merge` します。
3. `SECTION_FILE_VERSION`、`BOOK_CACHE_VERSION`、`CSS_CACHE_VERSION` が競合した場合は、このフォークの値より1つ大きい値にします。
   CrossPoint 公式と番号が重ならないように、それぞれ 120、112、120 から始めています。
4. `.github/workflows/release.yml` が競合した場合は、このフォークのタグ形式の確認、PR でのビルド、`SHA256SUMS` の作成を残します。
   対応機種が増えた場合は、`.github/README.md` の対応機種の一覧（日本語と英語）にも追加します。
5. `cmake -S test -B build/test && cmake --build build/test && ctest --test-dir build/test` と `pio run -e picco` を実行します。

## リリースするとき

1. `v2.1.0-tategaki.1` のようなタグで、GitHub のリリースを公開します。
   `2.1.0` の部分は `platformio.ini` の `version` と同じ値にし、末尾の番号はリリースのたびに1つ増やします。
   プレリリースには設定しません。端末の更新機能が、同じ版番号の CrossPoint 公式を新しい版と判断するためです。
2. `release.yml` がタグのソースをビルドし、対応する全機種の bin、`LICENSE`、`SHA256SUMS` をリリースに添付します。
   タグの形式や版番号が合わない場合は、ビルドせずにエラーで終了します。

`release.yml` か `scripts/build_release_license.py` を変更する PR では、同じビルドだけを行い、公開はしません。

## 制限

[仕様書の「既知の制限」](vertical-writing-spec.md#既知の制限)を参照してください。
