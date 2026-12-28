#!/usr/bin/env python3
"""
Generate test/epubs/vertical-writing-check.epub, a book for checking vertical writing on a device.

Each item shows a sample, then the correct result. Keep the results in line with
docs/vertical-writing-spec.md. The novel at the end is copied from the existing EPUB unchanged.
"""

import html
import io
import re
import zipfile
from pathlib import Path

from PIL import Image, ImageDraw

OUTPUT = Path(__file__).parent.parent / "test" / "epubs" / "vertical-writing-check.epub"

CSS = """html{writing-mode:vertical-rl;-webkit-writing-mode:vertical-rl;-epub-writing-mode:vertical-rl}
p{margin:0;text-indent:0}
h2{font-size:1.2em;margin:0 0 0 1em}
.indent{text-indent:1em}
.box{border:1px solid black;padding:0.5em;margin:0 0.5em}
.under{text-decoration:underline}
.over{text-decoration:overline}
.strike{text-decoration:line-through}
.dots{text-emphasis:filled sesame;-webkit-text-emphasis:filled sesame;-epub-text-emphasis-style:filled sesame}
.white{text-emphasis:open sesame}
.black{text-emphasis:filled circle}
.tcy{text-combine-upright:all;-webkit-text-combine:horizontal}
.top3{margin-top:3em}
.top2{margin-top:2em}
.end{text-align:right}
.center{text-align:center}
.end1{text-align:right;margin-bottom:1em}
img.wide{width:80%}
img.gaiji{width:1em;height:1em}
img.tall{width:1em;height:2em}
"""

HEAD = '<?xml version="1.0" encoding="utf-8"?>\n'
PAGE = HEAD + (
    '<!DOCTYPE html>\n<html xmlns="http://www.w3.org/1999/xhtml" xmlns:epub="http://www.idpf.org/2007/ops" '
    'xml:lang="ja" lang="ja"><head><title>{}</title><link rel="stylesheet" type="text/css" href="style.css"/></head>'
    "<body>{}</body></html>"
)
CONTAINER = HEAD + (
    '<container version="1.0" xmlns="urn:oasis:names:tc:opendocument:xmlns:container"><rootfiles>'
    '<rootfile full-path="OEBPS/package.opf" media-type="application/oebps-package+xml"/></rootfiles></container>'
)
PACKAGE = HEAD + (
    '<package xmlns="http://www.idpf.org/2007/opf" version="3.0" unique-identifier="id" xml:lang="ja">'
    '<metadata xmlns:dc="http://purl.org/dc/elements/1.1/">'
    '<dc:identifier id="id">urn:uuid:3b0f0f5c-8a53-4c0e-9d6c-1a5f6f2c7e03</dc:identifier>'
    "<dc:title>縦書き表示の確認</dc:title><dc:language>ja</dc:language>"
    '<meta property="dcterms:modified">2026-12-28T00:00:00Z</meta></metadata><manifest>'
    '<item id="nav" href="nav.xhtml" properties="nav" media-type="application/xhtml+xml"/>'
    '<item id="css" href="style.css" media-type="text/css"/>{}</manifest>'
    '<spine page-progression-direction="rtl">{}</spine></package>'
)

GAIJI = '<img class="gaiji" src="gaiji.png" alt="外字"/>'
TALL = '<img class="tall" src="tall.png" alt="縦長の外字"/>'
LONG = "この段落は行の折り返しを確認するための文章で、文字の大きさを変えても必ず二行以上になるように、少し長めに書いてある。"
NUMBERS = "".join(
    f"昨年は{1000 + i * 37}人、今年は{i}-{i + 5}月に{i * 3}%増の{i},{100 + i}円で、気温は{i}°C、COVID-{i}の影響。"
    for i in range(1, 15)
)


def ruby(text):
    """Turn 漢字《かんじ》 and ｜any text《ルビ》 into ruby elements."""
    text = html.escape(text, quote=False)
    text = re.sub(r"｜([^《｜]+)《([^》]+)》", r"<ruby>\1<rt>\2</rt></ruby>", text)
    return re.sub(r"([\u3400-\u9fff々〆ヶ]+)《([^》]+)》", r"<ruby>\1<rt>\2</rt></ruby>", text)


def ps(*lines):
    return "".join(f"<p>{ruby(line)}</p>" for line in lines)


def table(*rows):
    def row(cells, tag):
        return "<tr>" + "".join(f"<{tag}>{ruby(cell)}</{tag}>" for cell in cells) + "</tr>"

    return "<table>" + row(rows[0], "th") + "".join(row(cells, "td") for cells in rows[1:]) + "</table>"


# (title, sample, correct results)
ITEMS = [
    (
        "フリガナの基本",
        ps(
            "　私《わたし》は紫陽花《あじさい》の咲く庭《にわ》を歩《ある》いた。",
            "　東京都《とうきょうと》の図書館《としょかん》で、百科事典《ひゃっかじてん》を借りる。",
        )
        + "<p>　<ruby>漢<rt>かん</rt>字<rt>じ</rt></ruby>を<ruby>勉<rt>べん</rt>強<rt>きょう</rt></ruby>する。</p>"
        + "<p>　<ruby>薔薇<rp>（</rp><rt>ばら</rt><rp>）</rp></ruby>の花。</p>",
        [
            "フリガナは漢字の右側に縦に並びます。",
            "フリガナが漢字や隣の行の文字と重なりません。",
            "「薔薇」の前後に（　）は出ません。",
        ],
    ),
    (
        "長いフリガナ",
        ps(
            "　志《こころざし》を立て、承《うけたまわ》る。",
            "　彼は雷《かみなり》と稲妻《いなずま》を見た。",
            "　｜超電磁砲《レールガン》、｜永遠の炎《エターナルフレイム》。",
            "　掌《てのひら》掌《てのひら》掌《てのひら》。",
        ),
        [
            "漢字より長いフリガナも途中で欠けません。",
            "フリガナ同士が重ならず、必要に応じて漢字の前後が空きます。",
            "「レールガン」などの長音記号は縦の線です。",
        ],
    ),
    (
        "フリガナの細かい表示",
        ps("　客車《きゃくしゃ》、出張《しゅっちょう》、発表《はっぴょう》、珈琲《コーヒー》。")
        + "<p>　<b>太字の<ruby>漢字<rt>かんじ</rt></ruby></b>と、<ruby>AI<rt>エーアイ</rt></ruby>、"
        + "<ruby>12<rt>じゅうに</rt></ruby>、<ruby>第10回<rt>だい10かい</rt></ruby>。</p>"
        + '<p>　<span class="under">傍線を引いた<ruby>言葉<rt>ことば</rt></ruby></span>です。</p>',
        [
            "「ゃ・ゅ・っ・ょ」の位置が大きく崩れません。",
            "太字、英字、数字にもフリガナが付きます。",
            "傍線とフリガナは、どちらも読めます。",
        ],
    ),
    (
        "フリガナのある行とない行",
        ps(
            "　最初の行にはフリガナがありません。次の行にもありません。ここまで普通の文章が続いて、読書《どくしょ》という言葉が出ます。その後は再びフリガナのない文章が続き、行の間隔を比べられます。",
            "　長い文章の行末《ぎょうまつ》で折《お》り返《かえ》す場合《ばあい》も、漢字《かんじ》と読《よ》み仮名《がな》が離《はな》れずに、同《おな》じ行《ぎょう》の横《よこ》へ表示《ひょうじ》されることを確認《かくにん》します。",
        ),
        [
            "右端の行のフリガナも画面の外へ切れません。",
            "行を折り返しても、フリガナは対応する漢字の右にあります。",
            "【既知の制限】フリガナのある行は、ない行より幅が広くなります。",
        ],
    ),
    (
        "句読点と括弧",
        ps(
            "　はい、そうです。いいえ、違います。",
            "「かぎ括弧」『二重かぎ括弧』（丸括弧）",
            "【隅付き】〔亀甲〕〈山〉《二重山》［角］｛波｝",
            "　「本当に！」「なぜ？」「えっ⁉」「まさか‼」",
        ),
        [
            "「、」と「。」は、一文字分の枠の右上にあります。",
            "括弧は縦書き用の向きになり、文字を上下から囲みます。",
            "「！」「？」「⁉」「‼」は正立します。",
        ],
    ),
    (
        "長音、ダッシュ、小書き文字",
        ps(
            "　コーヒー、ケーキ、スーパーマーケット。",
            "　待って――そう言いかけて……黙った。",
            "　十時〜十二時、東京・大阪、Ａ：Ｂ、ａ＝ｂ。",
            "　ちょっと、キャッチャー、ウォッカ、ヴァイオリン、三ヶ月。",
        ),
        [
            "長音記号とダッシュは縦の線、三点リーダは縦に並ぶ点です。",
            "「〜」「：」「＝」は、右へ90度倒れます。",
            "小さい文字は枠の中で右上に寄ります。",
        ],
    ),
    (
        "くり返し記号",
        ps(
            "　人々、時々、佐々木、ほゝえみ、いすゞ、バナヽ、〆切。",
            "　いよ〳〵始まる。しみ〴〵と思う。",
            "　ます〳〵、とき〴〵、いろ〳〵。",
        ),
        ["「〳」と「〵」は上下につながり、縦に長い「く」の字に見えます。", "「〴」には濁点が付きます。"],
    ),
    (
        "数字と記号",
        ps(
            "　令和8年12月26日、5人で3回。",
            "　10-20人が参加した。2026-12-26に発売。",
            "　気温は25°Cだった。価格は£20です。",
            "　5×3の表を作る。5Gで10%増えた。",
            "　午後12:30、1/2。",
            "　第１章、１２３、二〇二六年、①②③、Ⅳ。",
        ),
        [
            "数字と記号は、ハイフンとコロンを除いて正立します。半角の1桁と2桁の数字、「5G」、「°C」は横に並びます。",
            "「10-20」などのハイフンは縦の線、「12:30」のコロンは横に並んだ二つの点になります。",
            "全角数字、漢数字、丸数字、ローマ数字も正立します。",
        ],
    ),
    (
        "3桁以上の数字",
        ps("　2026年に100人。", "　10,000円を払う。", "　約3.5倍、3.14、99.9%。") + "<p>　<b>2026-12-26</b>（太字）。</p>",
        ["半角の3桁以上の数字と小数は、1字ずつ縦に並びます。太字でも同じです。", "カンマと小数点は、数字の右寄りに付きます。"],
    ),
    (
        "英字と記号",
        "<p>　Hello, World! という<i>italic</i>と<b>bold</b>。</p>"
        + ps(
            "　COVID-19とiPhone15、1990’s。",
            "　A4判の紙で10km。",
            "　https://example.com/2026/12-26を見る。",
            "　ＡＢＣ、ＮＨＫ、㎏、℃、№、※、★。",
            "　矢印の→。",
        ),
        [
            "半角の英字は、一緒に書かれた数字も含めて、右へ90度倒れます。",
            "全角の英字、「㎏」「℃」「№」「※」「★」は正立します。",
            "【既知の制限】「10km」の数字は単位と一緒に倒れます。",
            "【既知の制限】矢印の「→」は下向きになります。",
        ],
    ),
    (
        "縦中横",
        "<p>　「何!?」「えっ!!」</p>"
        '<p>　第<span class="tcy">100</span>回、<span class="tcy">A4</span>判、<span class="tcy">2024</span>年。</p>'
        '<p>　指定なしの100と2024年。<span class="tcy">12345</span>人。</p>',
        [
            "「!?」と「!!」は横に並びます。",
            "「第100回、A4判、2024年」の数字と英字は、本の指定により横に並びます。「2024」は小さくなります。",
            "指定のない「100」と「2024」は、1字ずつ縦に並びます。",
            "「12345」は指定がありますが、5文字以上のため、1字ずつ縦に並びます。",
        ],
    ),
    (
        "長い段落の数字",
        f"<p>　{NUMBERS}</p>",
        [
            "行の終わりがそろい、文字が重なったり、画面からはみ出したりしません。",
            "「COVID-1」などの数字は英字と一緒に倒れたままになります。",
        ],
    ),
    (
        "傍点",
        '<p>　<span class="dots">ここが、大事な「言葉」</span>である。</p>'
        '<p>　<span class="white">白いゴマ</span>と<span class="black">黒い丸</span>。</p>'
        '<p>　<span class="dots">この<ruby>漢字<rt>かんじ</rt></ruby>の横</span>。</p>'
        "<p>　<ruby>重<rt>﹅</rt>要<rt>﹅</rt></ruby>（フリガナで付けた傍点）。</p>",
        [
            "文字の右側に点が付きます。読点とかぎ括弧には付きません。",
            "「漢字」には、点の代わりにフリガナが付きます。",
            "【既知の制限】点のある行は、フリガナのある行と同じように幅が広くなります。",
        ],
    ),
    (
        "傍線と取り消し線",
        f'<p>　<span class="over">{LONG}</span></p>'
        '<p>　<span class="under">下線の指定</span>と、<span class="strike">取り消した文字</span>。</p>',
        [
            "長い文章の線と「下線の指定」の線は、どちらも文字の右側に付きます。",
            "行を折り返しても、線は次の行で続きます。",
            "取り消し線は文字の中央を縦に通ります。",
        ],
    ),
    (
        "注番号とリンク",
        '<p>　本文の途中に注を付けます<sup><a id="r1" href="#n1">1</a></sup>。'
        '二つ目の注です<sup><a id="r2" href="#n2">［2］</a></sup>。</p>'
        "<p>　化学式はH<sub>2</sub>O、面積は10m<sup>2</sup>です。</p>"
        '<p>　<a href="c00.xhtml">使い方のページへのリンク</a></p><p>　</p>'
        '<p id="n1">1　一つ目の注の内容です。<a href="#r1">戻る</a></p>'
        '<p id="n2">2　二つ目の注の内容です。<a href="#r2">戻る</a></p>',
        ["注番号は小さく表示され、行の右側に寄ります。", "リンクを開くと、リンク先のページが表示されます。"],
    ),
    (
        "字下げ",
        "<p>　全角スペースで一字下げた段落です。二行目からは、行の先頭が画面の上端にそろいます。</p>"
        '<p class="indent">スタイルで一字下げを指定した段落です。二行目からは、行の先頭が画面の上端にそろいます。</p>'
        '<p class="indent">　両方を指定した段落です。二重に下がらず、一つ目の段落と同じ一字下げになります。</p>'
        "<p>字下げを指定していない段落です。</p>",
        [
            "全角スペースで始まる一つ目と三つ目の段落は、一字分だけ下がります。",
            "二つ目と四つ目の段落の字下げは、設定の Text Settings にある Paragraph Indentation に従い、同じ幅になります。初期設定では半角スペース二つ分です。",
        ],
    ),
    (
        "禁則処理",
        ps(
            "　行の先頭に句読点、閉じ括弧、小さい文字が来ないことを確認します。「はい」、「いいえ」、「ちょっと」、「コーヒー」、「キャッチャー」、「ショッピング」、「ティーカップ」、「ウォーキング」、「シャッター」、「チョコレート」、「ミュージック」、「フィッシュ」、「ニュース」、「パーティー」、「ジャーナリスト」。"
        ),
        ["行頭に「、」「。」「」」「ー」や小さい文字がありません。", "行末に「「」がありません。"],
    ),
    (
        "配置、箇条書き、枠",
        '<p class="top3">上から三字下げた段落です。</p><p class="end">下にそろえた行</p>'
        '<p class="center">中央にそろえた行</p>'
        "<ul><li>箇条書きの一つ目</li><li>箇条書きの二つ目</li></ul>"
        "<ol><li>番号付きの一つ目</li><li>番号付きの二つ目</li></ol>"
        '<div class="box"><p>枠で囲んだ段落です。文字は枠線に重なりません。</p></div>',
        [
            "配置と字下げは、文字の並ぶ上下方向に適用されます。",
            "「下にそろえた行」と「中央にそろえた行」の位置は、設定の Text Settings にある Alignment を Book's Style にすると、本の指定どおりになります。",
            "番号付きの項目の番号が正立し、ピリオドが番号の右下に付きます。",
            "枠線は四辺がつながります。",
        ],
    ),
    (
        "画像",
        '<p>　小さい画像の前の文章です。</p><p><img src="small.png" alt="上向きの矢印"/></p>'
        "<p>　小さい画像の後の文章です。</p>"
        '<p><img class="wide" src="large.png" alt="上向きの矢印"/></p><p>　大きい画像の後の文章です。</p>',
        [
            "矢印は上を向き、画像は回転しません。",
            "画像の四辺の枠線が見え、文章と重なりません。",
            "矢印の下の帯は、左が黒く、右へ行くほど白くなります。",
        ],
    ),
    (
        "外字の画像",
        f"<p>{GAIJI}で始まる段落。葛{GAIJI}城市の{GAIJI}{GAIJI}と、「{GAIJI}」、縦長の{TALL}である。"
        f"{LONG}{GAIJI}{LONG}{GAIJI}{LONG}</p>",
        [
            "四角に斜線の画像が漢字と同じ大きさで行の中に入ります。文は途中で切れません。",
            "縦長の画像は二文字分の長さになります。",
        ],
    ),
    (
        "外字の多いページ",
        "<p>　" + f"文字{GAIJI}" * 60 + "</p>",
        [
            "ページを進めたり戻したりしても、画像が抜けたり、ずれたりしません。",
            "ページ送りが遅いと感じた場合や、次のページで画面が点滅した場合は、その内容を控えてください。",
        ],
    ),
    (
        "表",
        table(["品目", "数量", "産地"], ["りんご", "12", "青森県"], ["みかん", "34", "愛媛県《えひめけん》"])
        + "<p>　</p>"
        + table(["品目", "価格", "発売"], ["いちご", "1,234", "2026"], ["ぶどう", "980", "2025"]),
        [
            "右端の列が見出しの行で、左へ順に品目が並びます。",
            "罫線は途切れず、文字と重なりません。",
            "価格などの数字も正立します。",
            "【既知の制限】文字が大きい場合などに、「2026」が「20」と「26」に分かれることがあります。",
        ],
    ),
    (
        "文字の選択",
        f"<p>　前の文字{GAIJI}後ろの文字。</p><p>　2026年12月に10-20人が集まった。</p>",
        ["画像や数字をまたいで文字を選択し、ハイライトを保存しても、範囲がずれません。"],
    ),
    (
        "操作",
        ps(
            "　画面の操作を確認します。タッチ操作の項目は、対応している端末だけで確認してください。",
            "　タップでページを送るには、設定の Taps and gestures にある Next Page と Previous Page を Tap & Swipe にします。初期設定はスワイプだけです。進捗バーは、設定の Customise Status Bar で表示できます。",
            "　一　画面の左側をタップすると、次のページへ進みます。",
            "　二　画面の右側をタップすると、前のページへ戻ります。",
            "　三　左から右へのスワイプで、次のページへ進みます。",
            "　四　画面の下の進捗バーは右から左へ伸びます。",
            "　五　目次から、各項目を開けます。",
            "　六　ページ送りボタンの向きは、初期設定では横書きの本と同じです。設定の Reverse in Vertical Books をオンにすると、前後が入れ替わります。",
        ),
        [],
    ),
    (
        "長い文章",
        ps(
            "　この後に、泉鏡花の小説「高野聖」の全文があります。長い本での表示とページ送りを確認してください。",
            "　フリガナが多く、古い表記も含む文章です。",
        ),
        [
            "読み進めても、文字の欠け、重なり、行の乱れがありません。",
            "【既知の制限】フォントに入っていない漢字は「�」になります。",
        ],
    ),
]


def arrow_image(width, height):
    img = Image.new("L", (width, height), 255)
    draw = ImageDraw.Draw(img)
    draw.rectangle((0, 0, width - 1, height - 1), outline=0, width=4)
    cx, unit = width // 2, height // 8
    draw.polygon([(cx, unit), (cx - 2 * unit, 4 * unit), (cx + 2 * unit, 4 * unit)], fill=0)
    draw.rectangle((cx - unit // 2, 4 * unit, cx + unit // 2, 6 * unit), fill=0)
    for x in range(8, width - 8):
        draw.line((x, height * 7 // 8, x, height - 8), fill=255 * x // width)
    return img


def box_image(width, height):
    img = Image.new("L", (width, height), 255)
    draw = ImageDraw.Draw(img)
    draw.rectangle((4, 4, width - 5, height - 5), outline=0, width=8)
    draw.line((20, 20, width - 20, height - 20), fill=0, width=8)
    return img


def check_chapters():
    """Returns [(file name, title, XHTML page)]."""
    intro = ps(
        "　縦書きの表示を項目ごとに確認するための本です。",
        "　日本語フォントを選び、文字が縦書きになっていることを確かめてから始めてください。横書きの場合は設定の Writing Mode を Vertical にします。",
        "　各項目は、はじめに見本、次に【正しい表示】の順に並んでいます。見本が説明のとおりに見えれば正常です。",
        "　【既知の制限】と書いた表示は現在のファームウェアの仕様です。不具合ではありません。",
        "　おかしな表示があれば、項目の番号と端末の機種を控えてください。",
    )
    pages = [("この本の使い方", intro)]
    for number, (title, sample, results) in enumerate(ITEMS, 1):
        if results:
            sample += "<p>　</p><p><b>【正しい表示】</b></p>" + ps(*(f"・{result}" for result in results))
        pages.append((f"{number}　{title}", sample))
    return [
        (f"c{i:02}", title, PAGE.format(html.escape(title), f"<h2>{title}</h2>{body}"))
        for i, (title, body) in enumerate(pages)
    ]


def novel_chapters(epub_path):
    with zipfile.ZipFile(epub_path) as epub:
        names = sorted(name for name in epub.namelist() if re.fullmatch(r"OEBPS/n\d+\.xhtml", name))
        pages = [(Path(name).stem, epub.read(name).decode()) for name in names]
    return [(stem, html.unescape(re.search("<title>(.*?)</title>", page)[1]), page) for stem, page in pages]


def write_epub(path, chapters, images):
    items = "".join(f'<item id="{n}" href="{n}.xhtml" media-type="application/xhtml+xml"/>' for n, _, _ in chapters)
    items += "".join(f'<item id="{n}" href="{n}.png" media-type="image/png"/>' for n in images)
    toc = "".join(f'<li><a href="{n}.xhtml">{html.escape(title)}</a></li>' for n, title, _ in chapters)
    files = {
        "mimetype": "application/epub+zip",
        "META-INF/container.xml": CONTAINER,
        "OEBPS/package.opf": PACKAGE.format(items, "".join(f'<itemref idref="{n}"/>' for n, _, _ in chapters)),
        "OEBPS/nav.xhtml": PAGE.format("目次", f'<nav epub:type="toc"><h1>目次</h1><ol>{toc}</ol></nav>'),
        "OEBPS/style.css": CSS,
    }
    files.update((f"OEBPS/{name}.xhtml", page) for name, _, page in chapters)
    for name, image in images.items():
        png = io.BytesIO()
        image.save(png, "PNG")
        files[f"OEBPS/{name}.png"] = png.getvalue()
    with zipfile.ZipFile(path, "w") as epub:
        for name, data in files.items():
            # A fixed date keeps the file the same when nothing has changed.
            info = zipfile.ZipInfo(name, (2026, 1, 1, 0, 0, 0))
            info.compress_type = zipfile.ZIP_STORED if name == "mimetype" else zipfile.ZIP_DEFLATED
            epub.writestr(info, data)


if __name__ == "__main__":
    write_epub(
        OUTPUT,
        check_chapters() + novel_chapters(OUTPUT),
        {
            "small": arrow_image(200, 160),
            "large": arrow_image(600, 800),
            "gaiji": box_image(128, 128),
            "tall": box_image(128, 256),
        },
    )
    print(f"Created: {OUTPUT}")
