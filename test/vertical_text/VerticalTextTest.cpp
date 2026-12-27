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
int firstWordX(const char* text, const uint8_t indentSpaces) {
  GfxRenderer renderer;
  BlockStyle style;
  style.alignment = CssTextAlign::Left;
  ParsedText paragraph(false, false, style, indentSpaces);
  paragraph.addWord(text, EpdFontFamily::REGULAR);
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

TEST(VerticalTextRuns, OnlyOneOrTwoStandaloneDigitsAreTateChuYoko) {
  EXPECT_EQ(runsOf("8月26日"), (Runs{"8T", "月U", "26T", "日U"}));
  EXPECT_EQ(runsOf("2026年"), (Runs{"2026R", "年U"}));
  EXPECT_EQ(runsOf("5G"), (Runs{"5GR"}));
  EXPECT_EQ(runsOf("（12）"), (Runs{"（R", "12T", "）R"}));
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
}
