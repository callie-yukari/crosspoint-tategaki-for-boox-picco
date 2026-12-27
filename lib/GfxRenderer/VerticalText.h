#pragma once

#include <Utf8.h>

#include <cstdint>

// Vertical Japanese text (tategaki): character classes and run splitting.
//
// A vertical page is laid out by the ordinary horizontal engine with the inline
// and block axes swapped, and drawn with the logical frame turned 90 degrees
// clockwise (GfxRenderer::setVerticalMode). Latin text and the brackets and
// dashes that rotate with the line therefore need no special handling: drawing
// them normally is already right. Only the characters below are turned back upright.
namespace verticalText {

// Conversion between the screen and the turned frame, whose x runs down the screen and
// whose y runs from the right edge to the left. `screenWidth` is the width of the upright
// area, whichever frame the renderer is in. A point is a 1x1 box.
struct Box {
  int x, y, width, height;
};
constexpr Box toScreen(const Box box, const int screenWidth) {
  return {screenWidth - box.y - box.height, box.x, box.height, box.width};
}
constexpr Box toFrame(const Box box, const int screenWidth) {
  return {box.y, screenWidth - box.x - box.width, box.height, box.width};
}

// Fullwidth characters that stay upright in a vertical line.
constexpr bool isFullWidth(const uint32_t cp) {
  return (cp >= 0x2E80 && cp <= 0x9FFF) || (cp >= 0xAC00 && cp <= 0xD7AF) || (cp >= 0xF900 && cp <= 0xFAFF) ||
         (cp >= 0xFE30 && cp <= 0xFE4F) || (cp >= 0xFF01 && cp <= 0xFF60) || (cp >= 0xFFE0 && cp <= 0xFFE6) ||
         (cp >= 0x20000 && cp <= 0x3FFFF);
}

// Fullwidth punctuation that turns with the line. The other rotated marks
// (U+2014, U+2015, U+2025, U+2026, quotation marks) are outside isFullWidth().
constexpr bool rotatesWithLine(const uint32_t cp) {
  return (cp >= 0x3008 && cp <= 0x3011) || (cp >= 0x3014 && cp <= 0x301F) || cp == 0x3030 || cp == 0x30A0 ||
         cp == 0x30FC || cp == 0xFF08 || cp == 0xFF09 || cp == 0xFF0D ||
         (cp >= 0xFF1A && cp <= 0xFF1E && cp != 0xFF1B) || cp == 0xFF3B || cp == 0xFF3D || cp == 0xFF3F ||
         (cp >= 0xFF5B && cp <= 0xFF60) || cp == 0xFFE3;
}

// Symbols outside the CJK blocks that Japanese fonts draw a full em wide and that stay upright.
constexpr bool isUprightSymbol(const uint32_t cp) {
  return cp == 0x203B || cp == 0x203C || (cp >= 0x2047 && cp <= 0x2049) || cp == 0x2103 || cp == 0x2116 ||
         (cp >= 0x2160 && cp <= 0x217F) || (cp >= 0x2460 && cp <= 0x24FF) || (cp >= 0x25A0 && cp <= 0x266F) ||
         (cp >= 0x2776 && cp <= 0x2793);
}

constexpr bool isUpright(const uint32_t cp) { return (isFullWidth(cp) && !rotatesWithLine(cp)) || isUprightSymbol(cp); }

// Commas and full stops move from the lower left of the em box to the upper right.
constexpr bool isCornerPunctuation(const uint32_t cp) {
  return cp == 0x3001 || cp == 0x3002 || cp == 0xFF0C || cp == 0xFF0E;
}

// Characters that carry an emphasis mark: fullwidth ones, except spaces and punctuation.
constexpr bool takesEmphasis(const uint32_t cp) {
  if (!isFullWidth(cp) || isCornerPunctuation(cp)) return false;
  switch (cp) {
    case 0x3000:  // ideographic space
    case 0x30FB:  // ・
    case 0xFF01:  // ！
    case 0xFF1B:  // ；
    case 0xFF1F:  // ？
      return false;
    default:
      return !rotatesWithLine(cp) || cp == 0x30FC;  // ー
  }
}

constexpr bool isSmallKana(const uint32_t cp) {
  switch (cp) {
    case 0x3041:  // ぁ
    case 0x3043:  // ぃ
    case 0x3045:  // ぅ
    case 0x3047:  // ぇ
    case 0x3049:  // ぉ
    case 0x3063:  // っ
    case 0x3083:  // ゃ
    case 0x3085:  // ゅ
    case 0x3087:  // ょ
    case 0x308E:  // ゎ
    case 0x3095:  // ゕ
    case 0x3096:  // ゖ
    case 0x30A1:  // ァ
    case 0x30A3:  // ィ
    case 0x30A5:  // ゥ
    case 0x30A7:  // ェ
    case 0x30A9:  // ォ
    case 0x30C3:  // ッ
    case 0x30E3:  // ャ
    case 0x30E5:  // ュ
    case 0x30E7:  // ョ
    case 0x30EE:  // ヮ
    case 0x30F5:  // ヵ
    case 0x30F6:  // ヶ
      return true;
    default:
      return cp >= 0x31F0 && cp <= 0x31FF;  // small katakana for Ainu
  }
}

// Offset of a small kana toward the upper right, in percent of the em. The values
// come from crosspoint-jp (MIT, Copyright (c) 2025 Dave Allie, Copyright (c) 2025 aBER),
// which measured them against the 'vert' glyphs of seven typefaces.
constexpr int SMALL_KANA_RIGHT_PERCENT = 11;
constexpr int SMALL_KANA_UP_PERCENT = 10;

// The em box around the baseline: 88% above, 12% below.
constexpr int EM_ASCENT_PERCENT = 88;
constexpr int emAscent(const int em) { return em * EM_ASCENT_PERCENT / 100; }
// Height of the em box's middle above the baseline.
constexpr int emMiddle(const int em) { return em * (EM_ASCENT_PERCENT - 50) / 100; }

// Tate-chu-yoko may reach a little into the space between lines, which keeps three digits
// legible. A wider run is scaled down to this.
constexpr int maxCombinedWidth(const int em) { return em * 5 / 4; }

enum class RunType : uint8_t {
  Rotated,     // drawn along the line
  Upright,     // one fullwidth character
  TateChuYoko  // characters set side by side in one em
};

// Leads the display form of a word that CSS sets as tate-chu-yoko. XML text cannot contain it.
constexpr char COMBINE_MARK = '\x01';

struct Run {
  const char* text;
  uint16_t length;  // bytes
  RunType type;
  uint32_t firstCp;
  uint32_t lastCp;

  // Characters side by side and symbols take one em, whatever the font's own width.
  bool takesOneEm() const { return type == RunType::TateChuYoko || isUprightSymbol(firstCp); }
};

// Reads the run starting at `text` and advances past it. Returns false at the end.
inline bool nextRun(const char*& text, Run& run) {
  const auto* p = reinterpret_cast<const unsigned char*>(text);
  if (*p == 0) return false;
  const auto isDigit = [](const unsigned char c) { return c >= '0' && c <= '9'; };
  const auto isMark = [](const unsigned char c) { return c == '!' || c == '?'; };
  const bool combined = *text == COMBINE_MARK;
  if (combined) ++p;
  run.text = reinterpret_cast<const char*>(p);
  run.firstCp = run.lastCp = utf8NextCodepoint(&p);
  if (combined) {
    run.type = RunType::TateChuYoko;
    while (*p) run.lastCp = utf8NextCodepoint(&p);
  } else if (isUpright(run.firstCp)) {
    run.type = RunType::Upright;
  } else {
    // ASCII digits beside other Latin text belong to it, so the whole stretch decides.
    size_t digits = isDigit(static_cast<unsigned char>(*text)) ? 1 : 0;
    size_t marks = isMark(static_cast<unsigned char>(*text)) ? 1 : 0;
    size_t count = 1;
    const bool ascii = run.firstCp < 0x80;
    while (*p) {
      const auto* next = p;
      const uint32_t cp = utf8NextCodepoint(&next);
      // A combining mark belongs to the letter before it.
      if (isUpright(cp) || ((cp < 0x80) != ascii && !utf8IsCombiningMark(cp))) break;
      if (isDigit(*p)) ++digits;
      if (isMark(*p)) ++marks;
      ++count;
      run.lastCp = cp;
      p = next;
    }
    const bool sideBySide = (digits == count && count <= 2) || (marks == count && count == 2);
    run.type = sideBySide ? RunType::TateChuYoko : RunType::Rotated;
  }
  text = reinterpret_cast<const char*>(p);
  run.length = static_cast<uint16_t>(text - run.text);
  return true;
}

}  // namespace verticalText
