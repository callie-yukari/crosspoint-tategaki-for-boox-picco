# CrossPoint 縦書き版 for BOOX Picco

[English](#crosspoint-with-vertical-writing-for-boox-picco)

電子書籍リーダー用のオープンソースファームウェア [CrossPoint Reader](https://github.com/crosspoint-reader/crosspoint-reader) に、日本語の縦書き表示を追加した非公式のフォークです。
CrossPoint 公式の v2.1.0 をもとにしています。

![縦書きの表示例。フリガナ付きの小説の2ページ](../docs/images/vertical-writing.png)

*このフォークの描画処理をパソコン上で実行して作った画像です（実機の写真ではありません）。本文は泉鏡花「高野聖」、書体は Noto Serif JP です。*

> [!IMPORTANT]
> **BOOX Picco での動作確認を目的とした、個人のプロジェクトです。**
> CrossPoint 公式が対応しているほかの端末でも動く可能性はありますが、制作者が動作を確認したのは BOOX Picco だけです。
> Picco でも、実機で確認したのは全体の表示、フリガナ、傍点、傍線、縦中横、外字画像が中心で、すべての機能は確認していません。
> 動作は保証しません。書き込みは自己責任で行ってください。

## できること

- EPUB の縦書き表示（フリガナ、傍点、傍線、縦中横、句読点と小書き仮名の位置調整、表、画像、行の中の外字画像を含む）
- 右から左へページを進める日本語・中国語の本の自動判定と、縦書き・横書きの手動切り替え
- 縦書きの向きに合わせたページ送り（タップとスワイプ）、文字の選択、リンクのタップ
- 縦書きの本だけ、ページ送りボタンの前後を入れ替える設定（左右にボタンがある端末向け）
- 行頭・行末禁則の対象文字の追加と、全角スペースで始まる段落の字下げの調整（横書きにも適用）

このほかの機能は CrossPoint 公式と同じです。[CrossPoint 公式の README](../README.md) と[ユーザーガイド](../USER_GUIDE.md)を参照してください。

## 設計の意図

CrossPoint 公式の更新を今後も取り込みやすいように、独自の実装を最小限にしています。

縦書き専用の組版処理は作っていません。
画面の幅と高さを入れ替えて CrossPoint 公式の処理で横書きとして組版し、描画するときに座標を右へ90度回転します。
漢字、仮名、数字、句読点、画像などは、回転した座標の中で正立させます。
行分割、フリガナ、表などは CrossPoint 公式の処理をそのまま使うため、公式での改善を縦書きにも取り込みやすくなります。

CrossPoint 公式にない機能のうち、縦書きと日本語の文字組みに関係しないものは追加していません。
CrossPoint 公式の README も書き換えず、このファイルを別に置いています。

詳しい仕様、その仕様にした理由、変更したファイルは、[縦書きの仕様と実装方法](../docs/vertical-writing-spec.md)にまとめています。
CrossPoint 公式の更新を取り込む手順は、[docs/vertical-writing.md](../docs/vertical-writing.md#crosspoint-公式の更新を取り込むとき) にあります。

## 使い方

### 書き込み

[リリース](https://github.com/callie-yukari/crosspoint-tategaki-for-boox-picco/releases)から、端末に合ったファームウェアをダウンロードします。
[CrossPoint 公式の書き込みページ](https://crosspointreader.com/install)で端末を選び、`Advanced options` の `Custom .bin` に指定します。

ファイル名は `crosspoint-<版>-<機種>.bin` です（Picco は `crosspoint-<版>-picco.bin`）。

理論上は、CrossPoint 公式 v2.1.0 が対応している次の機種で動作します。ただし、動作を確認したのは BOOX Picco だけです。

- BOOX Picco
- Xteink X3、X4（ファイル名では共通で `x3-x4`）、X4 Pro、X4 Classic（`x4c`）
- Seeed reTerminal Sticky
- M5PaperMono
- Metalio E-Ink 4
- EEGOREAD A4
- OnePage Reader
- Waveshare ESP32-S3-ePaper-3.97（ファイル名では `ws397`）

#### BOOX Picco の場合

書き込むと純正のアプリは上書きされます。純正に戻すときは、[Picco の公式サイト](https://www.booxtiles.com/firmware)から公式ファームウェアを書き込みます。
**作業の前に、必ず[書き込み手順](../docs/vertical-writing.md#picco-への書き込み)を読んでください。**

#### ほかの端末の場合

[CrossPoint 公式の書き込みページ](https://crosspointreader.com/install)の案内に従ってください。端末の選択肢には、上記の全機種が含まれています（2026年12月時点）。

- USB からの書き込みがロックされた Xteink の端末には、Xteink Unlocker を使う場合も含めて、書き込まないでください。CrossPoint 公式は、ロックされた端末に CrossPoint と CrossInk 以外のファームウェアを書き込むと、端末が起動しなくなったり、ほかのファームウェアに戻せなくなったりするおそれがあると[警告しています](../README.md#usb-locked-devices-xteink-unlocker)。
- 端末の `Check for Updates` は使わないでください。CrossPoint 公式の新しい版に置き換わり、縦書きの機能がなくなります。このフォークの更新版は、リリースからダウンロードして書き込んでください。

### 日本語フォント

CrossPoint に内蔵されている本文用フォントには、日本語の文字が含まれていません。
`Settings > Reader > Manage Fonts` で Noto Serif JP などをダウンロードし、`Text Settings` の `Font` で選んでください。

### 縦書きの設定

`Settings > Reader > Writing Mode` で選びます。

| 設定 | 動作 |
| --- | --- |
| `Auto`（初期値） | 右から左へページを進める日本語・中国語の本を縦書きにする |
| `Horizontal` | すべての本を横書きにする |
| `Vertical` | すべての本を縦書きにする |

表示や操作を実機で確認したい場合は、[確認用の EPUB](../test/epubs/vertical-writing-check.epub) を使えます。使い方は[こちら](../docs/vertical-writing.md#実機で表示を確認するとき)にあります。

### ページ送りボタンの反転

縦書きの本では、ページが右から左へ進みます。
ページ送りボタンが左右に付いている端末では、横書きのままの割り当てだと、ボタンの位置とページの進む向きが逆になります。
このような端末のために、縦書きの本だけボタンの前後を入れ替える設定を用意しました。
`Settings > Controls` の次の項目で、`Reverse in Vertical Books` をオンにします。

| 項目 | 対象のボタン | 想定している端末の例 |
| --- | --- | --- |
| `Side buttons` | 側面のボタン | Xteink X3、X4 Pro、X4C |
| `Front buttons`（タッチ操作に対応していない端末だけに表示） | 画面の下の左右のボタン | Xteink X3、X4、X4C |

初期設定はどちらもオフで、横書きの本と同じ向きです。
Picco のページ送りボタンは上下に並ぶ音量ボタンなので、オフのまま使うことを想定しています。
この設定も Picco 以外の端末では動作を確認していません。

### ビルド

[pioarduino 版の PlatformIO Core](https://github.com/pioarduino/platformio-core) が必要です。

```bash
git clone --recursive https://github.com/callie-yukari/crosspoint-tategaki-for-boox-picco
cd crosspoint-tategaki-for-boox-picco
pio run -e picco
```

ほかの端末向けにビルドする場合は、`picco` をその端末の環境名に変えてください。環境名は [platformio.ini](../platformio.ini) にあります（Xteink X3、X4 は `default`）。

## 主な制限

- 新しい Picco の一部では、タッチ用の部品が異なるためタッチ操作ができません（CrossPoint 公式 v2.1.0 と共通の問題、[Issue #4947](https://github.com/crosspoint-reader/crosspoint-reader/issues/4947)）。
- `iPhone15` や `10km` のように英字と組み合わせた半角数字は、横に倒して表示します。ただし、`5G` などの一部の表記と、本に縦中横の指定がある4文字までの語は正立させます。
- 縦書きではドロップキャップと Focus Reading を使えません。
- 著作権保護技術の LCP で保護された本には対応していません。CrossPoint 公式のリリースだけに含まれるキーが必要なためです。

ほかの制限は[仕様書の「既知の制限」](../docs/vertical-writing-spec.md#既知の制限)にあります。

## 参考にしたリポジトリ

- [crosspoint-reader/crosspoint-reader](https://github.com/crosspoint-reader/crosspoint-reader): このフォークのもとになったファームウェアです。縦書き以外のほぼすべての機能は CrossPoint 公式の開発者の方々によるものです。
- [zrn-ns/crosspoint-jp](https://github.com/zrn-ns/crosspoint-jp): CrossPoint 公式 v1.2.0 をもとにした、日本語の読書に特化したフォークです。縦書きの機能の内容と、小書き仮名の位置の調整値を参考にしました。組版と描画の処理は移植せず、CrossPoint 公式 v2.1.0 に合わせて新しく実装しています。

両プロジェクトの開発者の方々に感謝します。
このフォークは、CrossPoint、crosspoint-jp、BOOX のいずれの公式プロジェクトでもありません。

## ライセンス

CrossPoint 公式のライセンスを引き継いでいます。
CrossPoint 独自のコードは MIT License、ビルドしたファームウェアは wolfSSL を含むため GPLv3 です。
詳細は [LICENSE](../LICENSE) と [licenses/README.md](../licenses/README.md) を参照してください。
各リリースに添付した `LICENSE` には、ライセンスの全文とソースコードの入手先をまとめています。
crosspoint-jp も MIT License で公開されています（Copyright (c) 2025 Dave Allie、Copyright (c) 2025 aBER）。

---

# CrossPoint with vertical writing for BOOX Picco

[日本語](#crosspoint-縦書き版-for-boox-picco)

This is an unofficial fork of [CrossPoint Reader](https://github.com/crosspoint-reader/crosspoint-reader), the open-source e-reader firmware. It adds vertical writing (tategaki) for Japanese books and is based on the official CrossPoint v2.1.0.

The image at the top of this page was made by running this fork's rendering code on a computer. It is not a photo of the device.

> [!IMPORTANT]
> **This is a personal project, made to try vertical writing on the BOOX Picco.**
> It may also run on the other devices that the official CrossPoint supports, but the author has tested it only on the BOOX Picco.
> Even there, the checks on the device covered mainly the overall display, furigana, emphasis marks, side lines, tate-chu-yoko, and gaiji images, not every feature.
> There is no warranty. Flash it at your own risk.

## Features

- Vertical EPUB pages, including furigana, emphasis marks, lines beside the text (underline and overline), tate-chu-yoko, adjusted positions for punctuation and small kana, tables, images, and character-sized images in the line (gaiji)
- Automatic detection of Japanese and Chinese books that turn pages from right to left, with a manual switch between vertical and horizontal
- Page-turn taps and swipes, text selection, and link taps that match vertical pages
- A setting that swaps the page-turn buttons in vertical books only, for devices with buttons on the left and right
- More characters covered by the Japanese line-breaking rules, and no extra indent for paragraphs that start with an ideographic space (both also apply to horizontal text)

Everything else is the same as the official CrossPoint. See the [official CrossPoint README](../README.md) and the [User Guide](../USER_GUIDE.md).

## Design

The fork keeps its own code to a minimum so that updates from the official CrossPoint stay easy to merge.

It has no separate layout engine for vertical text. It swaps the width and height of the screen, runs CrossPoint's horizontal layout, and turns the coordinates 90 degrees clockwise when drawing. Kanji, kana, numbers, punctuation, and images are then set upright within the turned page. Line breaking, furigana, and tables use CrossPoint's code as is, which makes it easier to bring its improvements to vertical pages.

Apart from vertical writing and Japanese typesetting, the fork adds no features of its own. It also leaves the official CrossPoint README unchanged and keeps this file separately.

The [specification and implementation notes](../docs/vertical-writing-spec.md#vertical-writing-specification-and-implementation) describe the behavior, the reasons for it, and the files that changed. Steps for merging updates from the official CrossPoint are in [docs/vertical-writing.md](../docs/vertical-writing.md) (in Japanese).

## Usage

### Flashing

Download the file for your device from [Releases](https://github.com/callie-yukari/crosspoint-tategaki-for-boox-picco/releases).

File names have the form `crosspoint-<version>-<device>.bin`. The file for the Picco is `crosspoint-<version>-picco.bin`.

In theory, this fork runs on the following devices, which the official CrossPoint v2.1.0 supports. It has been tested only on the BOOX Picco.

- BOOX Picco
- Xteink X3 and X4 (both `x3-x4` in the file name), X4 Pro, and X4 Classic (`x4c`)
- Seeed reTerminal Sticky
- M5PaperMono
- Metalio E-Ink 4
- EEGOREAD A4
- OnePage Reader
- Waveshare ESP32-S3-ePaper-3.97 (`ws397` in the file name)

#### BOOX Picco

Flashing overwrites the stock app. To return to it, flash the official firmware from the [official Picco site](https://www.booxtiles.com/firmware).

1. Connect the Picco over USB. If it still runs the stock firmware, hold the power and volume-up buttons together for at least 10 seconds to enter flashing mode.
2. In desktop Chrome or Edge, open <https://crosspointreader.com/install>, choose `BOOX`, then `BOOX Picco`. Under `Advanced options`, choose `Custom .bin`, select the file, and press `Flash`.
3. Keep the cable connected until `Installation complete` appears, then hold the power button to restart.

If you build the firmware yourself, use `firmware.bin`. Do not use `firmware.factory.bin`, which also contains areas other than the app.

#### Other devices

Open <https://crosspointreader.com/install>, choose your device, and select the file with `Custom .bin` under `Advanced options`. As of December 2026, the page lists every device above.

- Do not flash an Xteink device whose USB flashing is locked, even with the Xteink Unlocker. The official CrossPoint [warns](../README.md#usb-locked-devices-xteink-unlocker) that firmware other than CrossPoint and CrossInk can permanently brick a locked device or leave it stuck on that firmware.
- Do not use `Check for Updates` on the device. It installs newer official CrossPoint releases, which have no vertical writing. To update this fork, download and flash a newer release.

### Japanese fonts

The built-in reader fonts have no Japanese characters. Download a font such as Noto Serif JP under `Settings > Reader > Manage Fonts`, then select it under `Font` in `Text Settings`.

### Writing mode

Choose a mode under `Settings > Reader > Writing Mode`.

| Setting | Behavior |
| --- | --- |
| `Auto` (default) | Japanese and Chinese books that turn pages from right to left are vertical |
| `Horizontal` | All books are horizontal |
| `Vertical` | All books are vertical |

To check the display and controls on your own device, use the [check EPUB](../test/epubs/vertical-writing-check.epub). It shows samples with descriptions of the correct result, in Japanese.

### Reversing the page-turn buttons

Vertical books run from right to left. On devices with page-turn buttons on the left and right, the assignment used for horizontal books is then the opposite of the direction of the pages. For these devices, a setting swaps the buttons in vertical books only. Turn on `Reverse in Vertical Books` for the following items under `Settings > Controls`.

| Item | Buttons | Intended for devices such as |
| --- | --- | --- |
| `Side buttons` | Buttons on the sides | Xteink X3, X4 Pro, X4C |
| `Front buttons` (shown only on devices without touch) | Left and right buttons below the screen | Xteink X3, X4, X4C |

Both are off by default, so the buttons work the same way as in horizontal books. The Picco turns pages with its volume buttons, which are arranged vertically, so the setting is meant to stay off there. Like the rest of this fork, it has not been tested on devices other than the Picco.

### Building

You need [pioarduino PlatformIO Core](https://github.com/pioarduino/platformio-core).

```bash
git clone --recursive https://github.com/callie-yukari/crosspoint-tategaki-for-boox-picco
cd crosspoint-tategaki-for-boox-picco
pio run -e picco
```

To build for another device, replace `picco` with the environment name for that device in [platformio.ini](../platformio.ini) (`default` for the Xteink X3 and X4).

## Main limitations

- Touch does not work on some newer Picco units, which use a different touch controller. The official CrossPoint v2.1.0 has the same problem ([Issue #4947](https://github.com/crosspoint-reader/crosspoint-reader/issues/4947)).
- Half-width digits combined with Latin letters, as in `iPhone15` and `10km`, are drawn sideways, except in a few forms such as `5G` and in words of up to four characters that the book marks as tate-chu-yoko.
- Drop caps and Focus Reading are not available on vertical pages.
- Books protected with LCP are not supported. They need a key that only the official CrossPoint releases contain.

See [Known limitations](../docs/vertical-writing-spec.md#known-limitations) for the full list.

## Repositories this fork builds on

- [crosspoint-reader/crosspoint-reader](https://github.com/crosspoint-reader/crosspoint-reader): the base of this fork. Almost everything other than vertical writing is the work of its contributors.
- [zrn-ns/crosspoint-jp](https://github.com/zrn-ns/crosspoint-jp): a fork of the official CrossPoint v1.2.0 made for reading Japanese. This fork follows its vertical writing feature set and uses its offset values for small kana. The layout and drawing code was not ported; it was written anew for the official CrossPoint v2.1.0.

Many thanks to the developers of both projects. This fork is not an official project of CrossPoint, crosspoint-jp, or BOOX.

## License

This fork keeps the license terms of the official CrossPoint. CrossPoint's original code is under the MIT License. The built firmware is under GPLv3 because it includes wolfSSL. See [LICENSE](../LICENSE) and [licenses/README.md](../licenses/README.md). The `LICENSE` file attached to each release contains the full license texts and the source locations.

crosspoint-jp is also released under the MIT License (Copyright (c) 2025 Dave Allie, Copyright (c) 2025 aBER).
