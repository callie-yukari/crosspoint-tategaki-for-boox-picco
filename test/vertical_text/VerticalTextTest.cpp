#include <Epub/CjkBreaks.h>
#include <Epub/ParsedText.h>
#include <Epub/VerticalLayout.h>
#include <Epub/blocks/TextBlock.h>
#include <GfxRenderer.h>
#include <gtest/gtest.h>

#include <memory>
#include <string>
#include <vector>

#include "lib/GfxRenderer/VerticalText.h"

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
    EXPECT_EQ(renderer.getVerticalText(), GfxRenderer::VerticalText::Off);
    EXPECT_EQ(x, 11);
  }
  page.verticalWidth = 440;
  {
    const VerticalPageScope scope(renderer, page, x, y);
    EXPECT_EQ(renderer.getVerticalText(), GfxRenderer::VerticalText::Draw);
    EXPECT_EQ(x, 7);
    EXPECT_EQ(y, renderer.getScreenWidth() - 11 - 440);
  }
  EXPECT_EQ(renderer.getVerticalText(), GfxRenderer::VerticalText::Off);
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
  EXPECT_FALSE(breaks(U'…', U'…'));
  EXPECT_FALSE(breaks(U'―', U'―'));
}

TEST(IdeographicSpaceIndent, ReplacesTheIndentSetting) {
  EXPECT_EQ(firstWordX("猫", 2), 8);
  EXPECT_EQ(firstWordX("　猫", 2), 0);
  EXPECT_EQ(firstWordX("　猫", 0), 0);
}
