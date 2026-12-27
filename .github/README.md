# CrossPoint 縦書き版 for BOOX Picco

[English](#crosspoint-with-vertical-writing-for-boox-picco)

電子書籍リーダー用のオープンソースファームウェア [CrossPoint Reader](https://github.com/crosspoint-reader/crosspoint-reader) に、日本語の縦書き表示を追加した非公式のフォークです。
本家の v2.1.0 を土台にしています。

![縦書きの表示例。フリガナ付きの小説の2ページ](../docs/images/vertical-writing.png)

*パソコン上でこのフォークの描画処理を実行した画像です（実機の写真ではありません）。本文は泉鏡花「高野聖」、書体は Noto Serif JP です。*

> [!IMPORTANT]
> **BOOX Picco での動作確認だけを目的とした、個人のプロジェクトです。**
> 本家が対応しているほかの端末では動作を確認していません。
> Picco でも確認は途中で、フリガナなどの細かい表示は実機での確認が済んでいません。
> 動作は保証しません。書き込みは自己責任で行ってください。

## できること

- EPUB の縦書き表示（フリガナ、縦中横、句読点と小書き仮名の位置調整、表、画像を含む）
- 右から左へページを進める日本語・中国語の本の自動判定と、縦書き・横書きの手動切り替え
- 縦書きに合わせた、タップとスワイプによるページ送りの向き、文字の選択、リンクのタップ
- 行頭・行末禁則の対象文字の追加と、全角スペースで始まる段落の字下げの調整（横書きにも適用）

このほかの機能は本家と同じです。[本家の README](../README.md) と[ユーザーガイド](../USER_GUIDE.md)を参照してください。

## 設計の意図

本家の更新を今後も取り込みやすいように、独自の実装を最小限にしています。

縦書き専用の組版処理は作っていません。
画面の幅と高さを入れ替えて本家の横書きの組版を行い、描画するときに座標を右へ90度回転します。
漢字、仮名、1～2桁の数字、句読点、画像などは、回転した座標の中で正立させます。
行分割、フリガナ、表などは本家の処理をそのまま使うため、本家での改善を縦書きにも取り込みやすくなります。

本家にない機能のうち、縦書きと日本語の文字組みに関係しないものは追加していません。
本家の README も書き換えず、このファイルを別に置いています。

詳しい仕様、その仕様にした理由、変更したファイルは、[縦書きの仕様と実装方法](../docs/vertical-writing-spec.md)にまとめています。
本家の更新を取り込む手順は、[docs/vertical-writing.md](../docs/vertical-writing.md#本家の更新を取り込むとき) にあります。

## 使い方

### 書き込み

[リリース](https://github.com/callie-yukari/crosspoint-tategaki-for-boox-picco/releases)から、ビルド済みのファームウェア `crosspoint-<版>-picco.bin` をダウンロードします。
[本家の書き込みページ](https://crosspointreader.com/install)で BOOX Picco を選び、`Advanced options` の `Custom .bin` に指定します。

書き込むと純正のアプリは上書きされ、本家のサイトに Picco の純正ファームウェアはありません。
純正に戻す可能性がある場合は、先にバックアップを取ってください。
**作業の前に、必ず[書き込み手順](../docs/vertical-writing.md#picco-への書き込み)を読んでください。**

### 日本語フォント

本家に内蔵されている本文用フォントには、日本語の文字が含まれていません。
`Settings > Reader > Manage Fonts` で Noto Serif JP などをダウンロードし、`Font Family` で選んでください。

### 縦書きの設定

`Settings > Reader > Writing Mode` で選びます。

| 設定 | 動作 |
| --- | --- |
| `Auto`（初期値） | 右から左へページを進める日本語・中国語の本を縦書きにする |
| `Horizontal` | すべての本を横書きにする |
| `Vertical` | すべての本を縦書きにする |

ページ送りボタン（Picco では音量ボタン）の向きは、初期設定では横書きの本と同じです。
縦書きの本だけ前後を入れ替えるには、`Settings > Controls` の `Side buttons` で `Reverse in Vertical Books` をオンにします。

### ビルド

[pioarduino 版の PlatformIO Core](https://github.com/pioarduino/platformio-core) が必要です。

```bash
git clone --recursive https://github.com/callie-yukari/crosspoint-tategaki-for-boox-picco
cd crosspoint-tategaki-for-boox-picco
pio run -e picco
```

## 主な制限

- 新しい Picco の一部は、タッチ用の部品が異なるためタッチ操作が動きません（本家 v2.1.0 と共通の問題、[Issue #4947](https://github.com/crosspoint-reader/crosspoint-reader/issues/4947)）。
- 3桁以上の半角数字と半角の `!?` は、横に倒して表示します。
- 縦書きでは、ドロップキャップと Focus Reading を使えません。

ほかの制限は[仕様書の「既知の制限」](../docs/vertical-writing-spec.md#既知の制限)にあります。

## 参考にしたリポジトリ

- [crosspoint-reader/crosspoint-reader](https://github.com/crosspoint-reader/crosspoint-reader): このフォークの土台です。縦書き以外のほぼすべての機能は、本家の開発者の方々によるものです。
- [zrn-ns/crosspoint-jp](https://github.com/zrn-ns/crosspoint-jp): 本家 v1.2.0 をもとに、日本語の読書に特化したフォークです。縦書きの機能の内容と、小書き仮名の位置の調整値を参考にしました。組版と描画の処理は移植せず、本家 v2.1.0 に合わせて新しく実装しています。

両プロジェクトの開発者の方々に感謝します。
このフォークは、CrossPoint、crosspoint-jp、BOOX のいずれの公式プロジェクトでもありません。

## ライセンス

本家のライセンスを引き継いでいます。
CrossPoint 独自のコードは MIT License、ビルドしたファームウェアは wolfSSL を含むため GPLv3 です。
詳細は [LICENSE](../LICENSE) と [licenses/README.md](../licenses/README.md) を参照してください。
各リリースに添付した `LICENSE` には、ライセンスの全文とソースコードの入手先をまとめています。
crosspoint-jp も MIT License で公開されています（Copyright (c) 2025 Dave Allie、Copyright (c) 2025 aBER）。

---

# CrossPoint with vertical writing for BOOX Picco

[日本語](#crosspoint-縦書き版-for-boox-picco)

This is an unofficial fork of [CrossPoint Reader](https://github.com/crosspoint-reader/crosspoint-reader), the open-source e-reader firmware. It adds vertical writing (tategaki) for Japanese books and is based on upstream v2.1.0.

The image at the top of this page was made by running this fork's rendering code on a computer. It is not a photo of the device.

> [!IMPORTANT]
> **This is a personal project, meant only for trying vertical writing on the BOOX Picco.**
> It has not been tested on the other devices that upstream supports.
> Testing on the Picco is not finished either: details such as furigana have not yet been checked on the device.
> There is no warranty. Flash it at your own risk.

## Features

- Vertical EPUB pages, including furigana, upright one- and two-digit numbers (tate-chu-yoko), adjusted positions for punctuation and small kana, tables, and images
- Automatic detection of Japanese and Chinese books that turn pages from right to left, with a manual switch between vertical and horizontal
- Page-turn taps and swipes, text selection, and link taps that match vertical pages
- More characters covered by the Japanese line-breaking rules, and no extra indent for paragraphs that start with an ideographic space (both also apply to horizontal text)

Everything else is the same as upstream. See the [upstream README](../README.md) and the [User Guide](../USER_GUIDE.md).

## Design

The fork keeps its own code to a minimum so that upstream updates stay easy to merge.

It has no separate layout engine for vertical text. It swaps the width and height of the screen, runs upstream's horizontal layout, and turns the coordinates 90 degrees clockwise when drawing. Kanji, kana, one- and two-digit numbers, punctuation, and images are then set upright within the turned page. Line breaking, furigana, and tables use upstream's code as is, which makes it easier to bring upstream improvements to vertical pages.

Apart from vertical writing and Japanese typesetting, the fork adds no features of its own. It also leaves the upstream README unchanged and keeps this file separately.

The [specification and implementation notes](../docs/vertical-writing-spec.md#vertical-writing-specification-and-implementation) describe the behavior, the reasons for it, and the files that changed. Steps for merging upstream updates are in [docs/vertical-writing.md](../docs/vertical-writing.md) (in Japanese).

## Usage

### Flashing

1. **Back up the original firmware first if you may want to return to it.** Flashing overwrites the stock app, and the CrossPoint site does not offer the stock Picco firmware. In desktop Chrome or Edge, use `Back up full flash` at <https://crosspointreader.com/debug>. Do not publish the backup, because it may contain your Wi-Fi settings.
2. Download `crosspoint-<version>-picco.bin` from [Releases](https://github.com/callie-yukari/crosspoint-tategaki-for-boox-picco/releases).
3. Connect the Picco over USB. If it still runs the stock firmware, hold the power and volume-up buttons together for at least 10 seconds to enter flashing mode. Do this before the backup too.
4. Open <https://crosspointreader.com/install>, choose `BOOX`, then `BOOX Picco`. Under `Advanced options`, choose `Custom .bin`, select the file, and press `Flash`.
5. Keep the cable connected until `Installation complete` appears, then hold the power button to restart.

If you build the firmware yourself, use `firmware.bin`. Do not use `firmware.factory.bin`, which also contains areas other than the app.

### Japanese fonts

The built-in reader fonts have no Japanese characters. Download a font such as Noto Serif JP under `Settings > Reader > Manage Fonts`, then select it under `Font Family`.

### Writing mode

Choose a mode under `Settings > Reader > Writing Mode`.

| Setting | Behavior |
| --- | --- |
| `Auto` (default) | Japanese and Chinese books that turn pages from right to left are vertical |
| `Horizontal` | All books are horizontal |
| `Vertical` | All books are vertical |

By default, the page-turn buttons (the volume buttons on the Picco) work the same way in vertical and horizontal books. To swap them in vertical books only, turn on `Reverse in Vertical Books` for `Side buttons` under `Settings > Controls`.

### Building

You need [pioarduino PlatformIO Core](https://github.com/pioarduino/platformio-core).

```bash
git clone --recursive https://github.com/callie-yukari/crosspoint-tategaki-for-boox-picco
cd crosspoint-tategaki-for-boox-picco
pio run -e picco
```

## Main limitations

- Touch does not work on some newer Picco units, which use a different touch controller. Upstream v2.1.0 has the same problem ([Issue #4947](https://github.com/crosspoint-reader/crosspoint-reader/issues/4947)).
- Half-width numbers of three or more digits and half-width `!?` are drawn sideways.
- Drop caps and Focus Reading are not available on vertical pages.

See [Known limitations](../docs/vertical-writing-spec.md#known-limitations) for the full list.

## Repositories this fork builds on

- [crosspoint-reader/crosspoint-reader](https://github.com/crosspoint-reader/crosspoint-reader): the base of this fork. Almost everything other than vertical writing is the work of its contributors.
- [zrn-ns/crosspoint-jp](https://github.com/zrn-ns/crosspoint-jp): a fork of upstream v1.2.0 made for reading Japanese. This fork follows its vertical writing feature set and uses its offset values for small kana. The layout and drawing code was not ported; it was written anew for upstream v2.1.0.

Many thanks to the developers of both projects. This fork is not an official project of CrossPoint, crosspoint-jp, or BOOX.

## License

This fork keeps the upstream license terms. CrossPoint's original code is under the MIT License. The built firmware is under GPLv3 because it includes wolfSSL. See [LICENSE](../LICENSE) and [licenses/README.md](../licenses/README.md). The `LICENSE` file attached to each release contains the full license texts and the source locations.

crosspoint-jp is also released under the MIT License (Copyright (c) 2025 Dave Allie, Copyright (c) 2025 aBER).
