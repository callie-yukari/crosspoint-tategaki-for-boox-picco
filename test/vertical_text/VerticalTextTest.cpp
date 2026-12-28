#include <Epub.h>
#include <Epub/CjkBreaks.h>
#include <Epub/Page.h>
#include <Epub/ParsedText.h>
#include <Epub/VerticalLayout.h>
#include <Epub/blocks/TextBlock.h>
#include <Epub/parsers/ChapterHtmlSlimParser.h>
#include <GfxRenderer.h>
#include <gtest/gtest.h>

#include <algorithm>
#include <memory>
#include <string>
#include <vector>

#include "lib/GfxRenderer/VerticalText.h"
#include "test/ScopedTempDir.h"

namespace {

// Each run as its text and a letter: R(otated), U(pright) or T(ate-chu-yoko).
std::vector<std::string> runsOf(const char* text) {
  std::vector<std::string> runs;
  for (verticalText::Run run; verticalText::nextRun(text, run);) {
    runs.push_back(std::string(run.text, run.length) + "RUT"[static_cast<int>(run.type)]);
  }
  return runs;
}

using Runs = std::vector<std::string>;

// x of the first word of a paragraph laid out with the given indent setting.
int firstWordX(const char* text, const uint8_t indentSpaces, const uint8_t sizeSlot = 0) {
  GfxRenderer renderer;
  BlockStyle style;
  style.alignment = CssTextAlign::Left;
  ParsedText paragraph(false, false, style, indentSpaces);
  paragraph.addWord(text, EpdFontFamily::REGULAR, false, false, 0, 0, sizeSlot);
  int x = -1;
  paragraph.layoutAndExtractLines(renderer, 0, 400, [&](std::unique_ptr<TextBlock> block, auto) {
    if (x < 0) x = block->wordXpos(0);
  });
  return x;
}

constexpr uint16_t SCREEN_WIDTH = 480;
constexpr uint16_t SCREEN_HEIGHT = 800;

// Parses a body fragment for a vertical page on a SCREEN_WIDTH x SCREEN_HEIGHT text area.
std::vector<std::unique_ptr<Page>> verticalPages(const std::string& body, std::shared_ptr<Epub> epub = nullptr) {
  const std::string html = "<html><body>" + body + "</body></html>";
  const ScopedTempDir tempDir;
  const std::string path = (tempDir.path() / "vertical.xhtml").string();
  {
    HalFile file;
    EXPECT_TRUE(file.open(path.c_str(), "wb"));
    EXPECT_EQ(file.write(html.data(), html.size()), html.size());
  }
  GfxRenderer renderer;
  CssParser css(tempDir.path().string());
  std::vector<std::unique_ptr<Page>> pages;
  ChapterHtmlSlimParser parser(
      epub, path, renderer, 0, 1.0f, false, 0, SCREEN_WIDTH, SCREEN_HEIGHT, false, false,
      [&](std::unique_ptr<Page> page, auto, auto, auto) { pages.push_back(std::move(page)); }, true, "",
      (tempDir.path() / "image-").string(), 0, {}, nullptr, &css);
  parser.enableVertical(true);
  EXPECT_TRUE(parser.parseAndBuildPages());
  return pages;
}

// Every word of the pages, as its text, "/" and its ruby if any, and "|" and its display form if any.
std::vector<std::string> wordsOf(const std::vector<std::unique_ptr<Page>>& pages) {
  std::vector<std::string> words;
  for (const auto& page : pages) {
    for (const auto& element : page->elements) {
      if (element->getTag() != TAG_PageLine) continue;
      const auto& block = *static_cast<const PageLine&>(*element).getBlock();
      const auto& ruby = block.getRubyTexts();
      for (uint16_t i = 0; i < block.wordCount(); ++i) {
        std::string word = block.wordText(i);
        if (i < ruby.size() && !ruby[i].empty()) word += "/" + ruby[i];
        if (const char* form = block.displayForm(i)) word += std::string("|") + form;
        words.push_back(word);
      }
    }
  }
  return words;
}

// An image header of the given size, for an epub whose every image is this one.
std::shared_ptr<Epub> epubWithImage(const uint8_t width, const uint8_t height) {
  auto epub = std::make_shared<Epub>();
  epub->imageBytes = {'G', 'I', 'F', '8', '9', 'a', width, 0, height, 0};
  return epub;
}

struct GifProbeScope {
  GifProbeScope() { Epub::enableGifProbeForTest = true; }
  ~GifProbeScope() { Epub::enableGifProbeForTest = false; }
};

std::string repeated(const char* text, const int count) {
  std::string result;
  for (int i = 0; i < count; ++i) result += text;
  return result;
}

}  // namespace

TEST(VerticalTextRuns, KanjiAndKanaStandUprightAndLatinRotates) {
  EXPECT_EQ(runsOf("猫はABC"), (Runs{"猫U", "はU", "ABCR"}));
  EXPECT_EQ(runsOf("ー「」（）…"), (Runs{"ー「」（）…R"}));
  EXPECT_EQ(runsOf("、。※①"), (Runs{"、U", "。U", "※U", "①U"}));
  EXPECT_EQ(runsOf(""), Runs{});
}

TEST(VerticalTextRuns, OneOrTwoDigitsAreTateChuYokoAndLongerNumbersStack) {
  EXPECT_EQ(runsOf("8月26日"), (Runs{"8T", "月U", "26T", "日U"}));
  EXPECT_EQ(runsOf("2026年"), (Runs{"2U", "0U", "2U", "6U", "年U"}));
  EXPECT_EQ(runsOf("10,000円"), (Runs{"1U", "0U", ",U", "0U", "0U", "0U", "円U"}));
  EXPECT_EQ(runsOf("3.5"), (Runs{"3U", ".U", "5U"}));
  EXPECT_EQ(runsOf("1."), (Runs{"1T", ".U"}));
  EXPECT_EQ(runsOf("（12）"), (Runs{"（R", "12T", "）R"}));
}

TEST(VerticalTextRuns, SignsStandUprightWithTheirDigits) {
  EXPECT_EQ(runsOf("10-20人"), (Runs{"10T", "-R", "20T", "人U"}));
  EXPECT_EQ(runsOf("2026-12-26"), (Runs{"2U", "0U", "2U", "6U", "-R", "12T", "-R", "26T"}));
  EXPECT_EQ(runsOf("25°Cだ"), (Runs{"25T", "°CT", "だU"}));
  EXPECT_EQ(runsOf("45°"), (Runs{"45T", "°U"}));
  EXPECT_EQ(runsOf("は£20"), (Runs{"はU", "£U", "20T"}));
  EXPECT_EQ(runsOf("€5"), (Runs{"€U", "5T"}));
  EXPECT_EQ(runsOf("100%"), (Runs{"1U", "0U", "0U", "%U"}));
  EXPECT_EQ(runsOf("5×3"), (Runs{"5T", "×U", "3T"}));
  EXPECT_EQ(runsOf("12:30"), (Runs{"12T", ":R", "30T"}));
  EXPECT_EQ(runsOf("(10)"), (Runs{"(R", "10T", ")R"}));
  EXPECT_EQ(runsOf("10〜20%"), (Runs{"10T", "〜R", "20T", "%U"}));
  EXPECT_EQ(runsOf("10–20"), (Runs{"10T", "–R", "20T"}));
  EXPECT_EQ(runsOf("’26"), (Runs{"’R", "26T"}));
  // Other signs outside ASCII and Latin end the stretch, so the digits are judged without them.
  EXPECT_EQ(runsOf("≥100"), (Runs{"≥R", "1U", "0U", "0U"}));
}

TEST(VerticalTextRuns, OneDigitAndACapitalAreTateChuYoko) {
  EXPECT_EQ(runsOf("5Gで"), (Runs{"5GT", "でU"}));
  EXPECT_EQ(runsOf("4K/8K"), (Runs{"4KT", "/U", "8KT"}));
  for (const char* text : {"15G", "3.5G", "5GHz", "5g", "G5"}) {
    EXPECT_EQ(runsOf(text), (Runs{std::string(text) + "R"})) << text;
  }
}

TEST(VerticalTextRuns, DigitsInWordsTurnWithThem) {
  for (const char* text : {"COVID-19", "10-year", "A4", "iPhone15", "5kg", "v2.1.0", "No.5", "é12", "12é", "3-D",
                           "https://example.com/2026/12-26", "25°Cx", "5²", "1990’s", "don’t"}) {
    EXPECT_EQ(runsOf(text), (Runs{std::string(text) + "R"})) << text;
  }
}

TEST(VerticalTextRuns, CellsAreMeasuredInEms) {
  const auto cells = [](const char* text) {
    std::vector<int> result;
    for (verticalText::Run run; verticalText::nextRun(text, run);) result.push_back(run.cell(20));
    return result;
  };
  EXPECT_EQ(cells("1,000-25%"), (std::vector<int>{20, 10, 20, 20, 20, 0, 20, 20}));
  EXPECT_EQ(cells("猫※A-1"), (std::vector<int>{0, 20, 0}));
}

TEST(VerticalTextRuns, TwoExclamationOrQuestionMarksAreTateChuYoko) {
  EXPECT_EQ(runsOf("何!?」"), (Runs{"何U", "!?T", "」R"}));
  EXPECT_EQ(runsOf("え!!"), (Runs{"えU", "!!T"}));
  EXPECT_EQ(runsOf("え!"), (Runs{"えU", "!R"}));
  EXPECT_EQ(runsOf("え!!!"), (Runs{"えU", "!!!R"}));
  EXPECT_EQ(runsOf("Yes!?"), (Runs{"Yes!?R"}));
  EXPECT_EQ(runsOf("1!"), (Runs{"1T", "!U"}));
  EXPECT_EQ(runsOf("10!?"), (Runs{"10T", "!?T"}));
  EXPECT_EQ(runsOf("10!!!"), (Runs{"10T", "!U", "!U", "!U"}));
}

TEST(VerticalTextRuns, ACombinedWordIsOneRun) {
  EXPECT_EQ(runsOf("\x01"
                   "100"),
            (Runs{"100T"}));
}

TEST(VerticalTextRuns, EmphasisSkipsSpacesPunctuationAndLatin) {
  for (const char32_t cp : U"猫はっーゝ々Ａ") {
    if (cp) EXPECT_TRUE(verticalText::takesEmphasis(cp)) << std::hex << static_cast<uint32_t>(cp);
  }
  for (const char32_t cp : U"　、。・！？「」（）〜…A1") {
    if (cp) EXPECT_FALSE(verticalText::takesEmphasis(cp)) << std::hex << static_cast<uint32_t>(cp);
  }
}

TEST(VerticalTextRuns, CombiningMarksStayWithTheirLetter) {
  EXPECT_EQ(runsOf("x\u0304y猫"), (Runs{"x\u0304yR", "猫U"}));
}

TEST(VerticalFrame, TurnsBoxesClockwiseAndBack) {
  using namespace verticalText;
  // The top right corner of the screen is where the first line starts.
  const Box corner = toFrame({SCREEN_WIDTH - 10, 0, 10, 20}, SCREEN_WIDTH);
  EXPECT_EQ(corner.x, 0);
  EXPECT_EQ(corner.y, 0);
  EXPECT_EQ(corner.width, 20);
  EXPECT_EQ(corner.height, 10);
  const Box back = toScreen(toFrame({30, 40, 50, 60}, SCREEN_WIDTH), SCREEN_WIDTH);
  EXPECT_EQ(back.x, 30);
  EXPECT_EQ(back.y, 40);
  EXPECT_EQ(back.width, 50);
  EXPECT_EQ(back.height, 60);
}

TEST(VerticalBook, AutoNeedsRightToLeftPagesAndAVerticalLanguage) {
  using verticalLayout::isVerticalBook;
  for (const char* language : {"ja", "ja-JP", "JA", "jpn", "zh-TW", "zh_Hant"}) {
    EXPECT_TRUE(isVerticalBook(WritingMode::Auto, true, language)) << language;
    EXPECT_FALSE(isVerticalBook(WritingMode::Auto, false, language)) << language;
  }
  for (const char* language : {"", "ar", "he", "en", "jav"}) {
    EXPECT_FALSE(isVerticalBook(WritingMode::Auto, true, language)) << language;
  }
  EXPECT_TRUE(isVerticalBook(WritingMode::Vertical, false, "en"));
  EXPECT_FALSE(isVerticalBook(WritingMode::Horizontal, true, "ja"));
}

TEST(VerticalBook, BoxSidesTurnWithTheLine) {
  CssStyle style;
  style.marginTop.value = 1;
  style.marginRight.value = 2;
  style.marginBottom.value = 3;
  style.marginLeft.value = 4;
  style.defined.marginTop = 1;
  verticalLayout::turnBoxSides(style);
  // The top of the screen is where a line starts, the right side where the first line is.
  EXPECT_EQ(style.marginLeft.value, 1);
  EXPECT_EQ(style.marginTop.value, 2);
  EXPECT_EQ(style.marginRight.value, 3);
  EXPECT_EQ(style.marginBottom.value, 4);
  EXPECT_TRUE(style.defined.marginLeft);
  EXPECT_FALSE(style.defined.marginTop);
}

TEST(VerticalPage, ScopeMapsTheScreenOffsetAndRestoresTheRenderer) {
  GfxRenderer renderer;
  Page page;
  int x = 11;
  int y = 7;
  {
    const VerticalPageScope scope(renderer, page, x, y);
    EXPECT_EQ(renderer.getVerticalMode(), GfxRenderer::VerticalMode::Off);
    EXPECT_EQ(x, 11);
  }
  page.verticalWidth = 440;
  {
    const VerticalPageScope scope(renderer, page, x, y);
    EXPECT_EQ(renderer.getVerticalMode(), GfxRenderer::VerticalMode::Draw);
    EXPECT_EQ(x, 7);
    EXPECT_EQ(y, renderer.getScreenWidth() - 11 - 440);
  }
  EXPECT_EQ(renderer.getVerticalMode(), GfxRenderer::VerticalMode::Off);
}

TEST(VerticalPage, LinesFillTheScreenHeightAndStackAcrossItsWidth) {
  const auto pages = verticalPages("<p>" + repeated("猫", 5000) + "</p>");
  ASSERT_GT(pages.size(), 1u);
  int longestLine = 0;
  int lastLine = 0;
  for (const auto& page : pages) {
    EXPECT_EQ(page->verticalWidth, SCREEN_WIDTH);
    for (const auto& element : page->elements) {
      ASSERT_EQ(element->getTag(), TAG_PageLine);
      const auto& block = *static_cast<const PageLine&>(*element).getBlock();
      const uint16_t last = block.wordCount() - 1;
      const int wordWidth = GfxRenderer().getTextAdvanceX(0, block.wordText(last), EpdFontFamily::REGULAR);
      longestLine = std::max(longestLine, element->xPos + block.wordXpos(last) + wordWidth);
      lastLine = std::max<int>(lastLine, element->yPos);
    }
  }
  EXPECT_LE(longestLine, SCREEN_HEIGHT);
  EXPECT_GT(longestLine, SCREEN_WIDTH);
  EXPECT_LT(lastLine, SCREEN_WIDTH);
}

TEST(VerticalPage, LinksAreStoredInScreenCoordinates) {
  const auto pages = verticalPages("<p>猫猫<a href=\"#note\">注</a></p>");
  ASSERT_EQ(pages.size(), 1u);
  ASSERT_EQ(pages[0]->links.size(), 1u);
  const PageLink& link = pages[0]->links[0];
  // In the first column, at the right edge, below the two characters before it.
  EXPECT_EQ(link.x + link.width, SCREEN_WIDTH);
  EXPECT_GT(link.y, 0);
  EXPECT_LT(link.y, 100);
  // The narrow side of a marker is along the line.
  EXPECT_TRUE(link.contains(link.x, link.y + link.height + 5, 0, 0, link.height + 12));
  EXPECT_FALSE(link.contains(link.x - 1, link.y, 0, 0, link.height + 12));
}

TEST(VerticalPage, ImagesKeepTheirUprightSize) {
  const auto epub = std::make_shared<Epub>();
  epub->imageBytes = {'G', 'I', 'F', '8', '9', 'a', 200, 0, 100, 0};
  Epub::enableGifProbeForTest = true;
  const auto pages = verticalPages("<p><img src=\"wide.gif\"/></p>", epub);
  Epub::enableGifProbeForTest = false;
  ASSERT_EQ(pages.size(), 1u);
  ASSERT_EQ(pages[0]->elements.size(), 1u);
  ASSERT_EQ(pages[0]->elements[0]->getTag(), TAG_PageImage);
  const ImageBlock& image = static_cast<const PageImage&>(*pages[0]->elements[0]).getImageBlock();
  EXPECT_EQ(image.getWidth(), 200);
  EXPECT_EQ(image.getHeight(), 100);
}

TEST(VerticalPage, EmphasisIsRubyOnEachCharacter) {
  EXPECT_EQ(wordsOf(verticalPages("<p>は<span style=\"text-emphasis-style: filled sesame\">猫だ。</span>と</p>")),
            (Runs{"は", "猫/﹅", "だ/﹅", "。", "と"}));
  EXPECT_EQ(wordsOf(verticalPages("<p style=\"-epub-text-emphasis-style: open sesame\">猫"
                                  "<span style=\"text-emphasis: none\">は</span></p>")),
            (Runs{"猫/﹆", "は"}));
}

TEST(VerticalPage, RubyReplacesEmphasis) {
  EXPECT_EQ(wordsOf(verticalPages("<p style=\"text-emphasis: sesame\"><ruby>猫<rt>ねこ</rt></ruby>だ</p>")),
            (Runs{"猫/ねこ", "だ/﹅"}));
}

TEST(VerticalPage, EmphasisKeepsSourceOffsetsAndLineBreakRules) {
  const auto pages = verticalPages("<p><span style=\"text-emphasis: sesame\">" + repeated("猫。", 500) + "</span></p>");
  uint32_t expected = 0;
  for (const auto& page : pages) {
    for (const auto& element : page->elements) {
      const auto& block = *static_cast<const PageLine&>(*element).getBlock();
      EXPECT_STREQ(block.wordText(0), "猫");
      for (uint16_t i = 0; i < block.wordCount(); ++i) {
        EXPECT_EQ(block.wordSourceRange(i).start, expected++);
      }
    }
  }
  EXPECT_EQ(expected, 1000u);
}

TEST(VerticalPage, OverlineIsTheRightHandLine) {
  const auto pages = verticalPages("<p><span style=\"text-decoration: overline\">猫</span></p>");
  const auto& block = *static_cast<const PageLine&>(*pages.at(0)->elements.at(0)).getBlock();
  EXPECT_EQ(block.wordStyle(0), EpdFontFamily::UNDERLINE);
}

TEST(VerticalPage, CombinedTextIsOneWordWithItsOwnForm) {
  const auto combined = [](const std::string& text) {
    return wordsOf(verticalPages("<p>第<span style=\"text-combine-upright: all\">" + text + "</span>回</p>"));
  };
  EXPECT_EQ(combined("100"), (Runs{"第",
                                   "100|\x01"
                                   "100",
                                   "回"}));
  EXPECT_EQ(combined("1-2"), (Runs{"第",
                                   "1-2|\x01"
                                   "1-2",
                                   "回"}));
  EXPECT_EQ(combined("12345"), (Runs{"第", "12345", "回"}));
  EXPECT_EQ(combined("猫"), (Runs{"第", "猫", "回"}));
}

TEST(VerticalPage, WordsKeepTheirDigitsAcrossHyphens) {
  const auto words = [](const std::string& text) { return wordsOf(verticalPages("<p>" + text + "</p>")); };
  EXPECT_EQ(words("COVID-19の"), (Runs{"COVID-19", "の"}));
  EXPECT_EQ(words("COVID-19"), (Runs{"COVID-19"}));
  EXPECT_EQ(words("は10-year"), (Runs{"は", "10-year"}));
  EXPECT_EQ(words("5G-A"), (Runs{"5G-A"}));
  // Only a split that would leave a number on its own is prevented.
  EXPECT_EQ(words("well-known-19"), (Runs{"well-", "known-19"}));
  EXPECT_EQ(words("well-known"), (Runs{"well-", "known"}));
  EXPECT_EQ(words("COVID-19-variant"), (Runs{"COVID-19-", "variant"}));
  EXPECT_EQ(words("iPhone15-Pro"), (Runs{"iPhone15-", "Pro"}));
  // A number may still be split after its hyphens.
  EXPECT_EQ(words("2026-12-26に"), (Runs{"2026-", "12-", "26", "に"}));
}

TEST(VerticalPage, LongTextIsNotCutInsideANumber) {
  // Every alignment of the number against the parser's word buffer.
  for (int lead = 0; lead < 70; ++lead) {
    const auto words = wordsOf(verticalPages("<p>" + repeated("猫", lead) + "2026" + repeated("は", 70) + "</p>"));
    EXPECT_EQ(std::count(words.begin(), words.end(), "2026"), 1) << lead;
  }
}

TEST(HorizontalText, HyphensBesideDigitsStillAllowABreak) {
  ParsedText paragraph;
  paragraph.addWord("COVID-19", EpdFontFamily::REGULAR);
  EXPECT_EQ(paragraph.size(), 2u);
}

TEST(VerticalPage, CharacterSizedImagesStayInTheLine) {
  const GifProbeScope probe;
  const auto pages =
      verticalPages("<p>猫<img src=\"g.gif\" style=\"width:1em;height:1em\"/>は</p>", epubWithImage(64, 64));
  ASSERT_EQ(pages.size(), 1u);
  EXPECT_EQ(wordsOf(pages), (Runs{"猫", "　", "は"}));
  ASSERT_EQ(pages[0]->elements.size(), 2u);
  const auto& line = static_cast<const PageLine&>(*pages[0]->elements[0]);
  ASSERT_EQ(pages[0]->elements[1]->getTag(), TAG_PageImage);
  const auto& image = static_cast<const PageImage&>(*pages[0]->elements[1]);
  // 12 px (the fixture's CSS em) in the middle of the 16 px em box.
  EXPECT_EQ(image.getImageBlock().getWidth(), 12);
  EXPECT_EQ(image.getImageBlock().getHeight(), 12);
  EXPECT_EQ(image.xPos, line.xPos + line.getBlock()->wordXpos(1) + 2);
  // The character after the image keeps its place in the source text.
  EXPECT_EQ(line.getBlock()->wordSourceRange(2).start, 1u);
}

TEST(VerticalPage, LongInlineImagesTakeSeveralCharacters) {
  const GifProbeScope probe;
  const auto pages = verticalPages("<p>猫<img src=\"g.gif\"/>は</p>", epubWithImage(16, 32));
  EXPECT_EQ(wordsOf(pages), (Runs{"猫", "　　", "は"}));
  const auto& image = static_cast<const PageImage&>(*pages.at(0)->elements.at(1)).getImageBlock();
  EXPECT_EQ(image.getWidth(), 16);
  EXPECT_EQ(image.getHeight(), 32);
}

TEST(VerticalPage, InlineImagesContinueTheWordInTableCells) {
  const GifProbeScope probe;
  const auto epub = epubWithImage(16, 16);
  const auto xOfLastWord = [&](const char* body) {
    const auto pages = verticalPages(body, epub);
    const auto& block = *static_cast<const PageLine&>(*pages.at(0)->elements.at(0)).getBlock();
    EXPECT_EQ(block.wordCount(), 3);
    return block.wordXpos(2) - block.wordXpos(0);
  };
  EXPECT_EQ(xOfLastWord("<table><tr><td>猫<img src=\"g.gif\"/>は</td></tr></table>"),
            xOfLastWord("<p>猫<img src=\"g.gif\"/>は</p>"));
}

TEST(VerticalPage, InlineImagesInCombinedTextStayWholeWords) {
  const GifProbeScope probe;
  const auto epub = epubWithImage(16, 16);
  const auto firstX = [&](const char* body) {
    const auto pages = verticalPages(body, epub);
    return static_cast<const PageLine&>(*pages.at(0)->elements.at(0)).getBlock()->wordXpos(0);
  };
  EXPECT_EQ(firstX("<p><span style=\"text-combine-upright: all\"><img src=\"g.gif\"/></span>は</p>"),
            firstX("<p><img src=\"g.gif\"/>は</p>"));
}

TEST(VerticalPage, InlineImagesAreNotPartOfTheSourceText) {
  const GifProbeScope probe;
  const auto pages = verticalPages("<p>猫<img src=\"g.gif\"/>は</p>", epubWithImage(16, 16));
  const auto range = static_cast<const PageLine&>(*pages.at(0)->elements.at(0)).getBlock()->wordSourceRange(1);
  EXPECT_EQ(range.start, 1u);
  EXPECT_EQ(range.end, 1u);
}

TEST(VerticalPage, NoImageIsLostWhenManyFollowEachOther) {
  const GifProbeScope probe;
  std::string body = "<p>猫";
  for (int i = 0; i < 300; ++i) body += "<img src=\"g.gif\"/>";
  const auto pages = verticalPages(body + "は</p>", epubWithImage(16, 16));
  int images = 0;
  for (const auto& page : pages) {
    for (const auto& element : page->elements) images += element->getTag() == TAG_PageImage;
  }
  EXPECT_EQ(images, 300);
}

TEST(VerticalPage, InlineImagesFollowTheirLinesAcrossPages) {
  const GifProbeScope probe;
  std::string body;
  for (int i = 0; i < 40; ++i) body += "<p>　" + repeated("猫", 97 + i % 5) + "<img src=\"g.gif\"/>　は</p>";
  const auto pages = verticalPages(body, epubWithImage(16, 16));
  ASSERT_GT(pages.size(), 1u);
  int images = 0;
  for (const auto& page : pages) {
    // An image sits over a blank that is not the indent and is followed by a space of the text.
    for (const auto& element : page->elements) {
      if (element->getTag() != TAG_PageImage) continue;
      ++images;
      const bool overBlank = std::any_of(page->elements.begin(), page->elements.end(), [&](const auto& other) {
        if (other->getTag() != TAG_PageLine || std::abs(other->yPos - element->yPos) > 4) return false;
        const auto& block = *static_cast<const PageLine&>(*other).getBlock();
        for (uint16_t i = 0; i + 1 < block.wordCount(); ++i) {
          if (block.wordXpos(i) == element->xPos && std::string(block.wordText(i)) == "　" &&
              block.wordSourceRange(i).start == block.wordSourceRange(i + 1).start) {
            return true;
          }
        }
        return block.wordXpos(block.wordCount() - 1) == element->xPos;
      });
      EXPECT_TRUE(overBlank);
    }
  }
  EXPECT_EQ(images, 40);
}

TEST(JapaneseLineBreaks, MarksStayWithTheirNeighbours) {
  const auto breaks = CjkBreaks::boundaryAllowsBreak;
  EXPECT_TRUE(breaks(U'猫', U'は'));
  for (const char32_t cp : U"ーっャゝ々・〜％") {
    if (cp) EXPECT_FALSE(breaks(U'あ', cp)) << std::hex << static_cast<uint32_t>(cp);
  }
  for (const char32_t cp : U"〝￥〒") {
    if (cp) EXPECT_FALSE(breaks(cp, U'あ')) << std::hex << static_cast<uint32_t>(cp);
  }
  // The two halves of the vertical kana repeat mark.
  EXPECT_FALSE(breaks(U'〳', U'〵'));
  EXPECT_FALSE(breaks(U'〴', U'〵'));
}

TEST(IdeographicSpaceIndent, ReplacesTheIndentSetting) {
  EXPECT_EQ(firstWordX("猫", 2), 8);
  EXPECT_EQ(firstWordX("　猫", 2), 0);
  EXPECT_EQ(firstWordX("　猫", 0), 0);
  // A paragraph that starts with an inline image is still indented.
  EXPECT_EQ(firstWordX("　", 2, ParsedText::WHOLE_WORD_FLAG), 8);
}
