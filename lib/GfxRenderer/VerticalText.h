#pragma once

#include <Utf8.h>

#include <algorithm>
#include <cstddef>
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
  Upright,     // one character
  TateChuYoko  // characters set side by side in one em
};

// Leads the display form of a word that CSS sets as tate-chu-yoko. XML text cannot contain it.
constexpr char COMBINE_MARK = '\x01';

constexpr bool isDigit(const uint32_t cp) { return cp >= '0' && cp <= '9'; }
constexpr bool isLatinCapital(const uint32_t cp) { return cp >= 'A' && cp <= 'Z'; }
constexpr bool isLatinLetter(const uint32_t cp) { return isLatinCapital(cp & ~0x20u); }
constexpr bool isMark(const uint32_t cp) { return cp == '!' || cp == '?'; }
constexpr bool isSeparator(const uint32_t cp) { return cp == ',' || cp == '.'; }

// Signs that stand upright beside digits. Other ASCII punctuation, such as - : ( ), turns with the line.
constexpr bool isUprightSign(const uint32_t cp) {
  switch (cp) {
    case '#':
    case '$':
    case '%':
    case '&':
    case '*':
    case '+':
    case '/':
    case '@':
    case 0x00A2:  // ¢
    case 0x00A3:  // £
    case 0x00A5:  // ¥
    case 0x00B0:  // °
    case 0x00B1:  // ±
    case 0x00D7:  // ×
    case 0x00F7:  // ÷
    case 0x2030:  // ‰
    case 0x2032:  // ′
    case 0x2033:  // ″
      return true;
    default:
      return isMark(cp) || isSeparator(cp) || (cp >= 0x20A0 && cp <= 0x20CF);  // currency
  }
}

// Dashes and the apostrophe, as in "10–20" and "1990’s". They turn with the line.
constexpr bool isRotatedSign(const uint32_t cp) {
  return (cp >= 0x2010 && cp <= 0x2013) || cp == 0x2019 || cp == 0x2212;
}

// Half-width text: Latin and the other non-CJK scripts, with the signs that numbers and words use.
constexpr bool isNarrow(const uint32_t cp) { return cp < 0x2000 || isRotatedSign(cp) || isUprightSign(cp); }

// True when half-width text is digits and signs, not a word, URL or model number. The only letters
// allowed are the one in "5G" and the scale in "25°C".
inline bool isNumber(const unsigned char* p, const unsigned char* const end) {
  bool hasDigit = false;
  uint32_t beforePrevious = 0;
  uint32_t previous = 0;
  while (p < end) {
    const uint32_t cp = utf8NextCodepoint(&p);
    if (isLatinLetter(previous) && (isDigit(cp) || isLatinLetter(cp))) return false;
    if (isLatinLetter(cp)) {
      const bool degrees = previous == 0x00B0 && (cp == 'C' || cp == 'F');
      const bool afterOneDigit =
          isLatinCapital(cp) && isDigit(previous) && !isDigit(beforePrevious) && !isSeparator(beforePrevious);
      if (!degrees && !afterOneDigit) return false;
    } else if (cp >= 0x80 && !isUprightSign(cp) && !isRotatedSign(cp)) {
      return false;
    }
    hasDigit = hasDigit || isDigit(cp);
    beforePrevious = previous;
    previous = cp;
  }
  return hasDigit;
}

struct Stretch {
  const unsigned char* begin;
  const unsigned char* end;
};

// The half-width text on both sides of byte `at`. Empty when either side has none.
inline Stretch narrowStretchAround(const char* text, const size_t at) {
  const auto* const start = reinterpret_cast<const unsigned char*>(text);
  const auto* const middle = start + at;
  Stretch stretch{start, middle};
  for (const auto* p = middle; *p && isNarrow(utf8NextCodepoint(&p));) stretch.end = p;
  if (stretch.end == middle) return {middle, middle};
  for (const auto* p = start; p < middle;) {
    if (!isNarrow(utf8NextCodepoint(&p))) stretch.begin = p;
  }
  return stretch.begin == middle ? Stretch{middle, middle} : stretch;
}

// True when byte `at` is inside a number.
inline bool splitsNumber(const char* text, const size_t at) {
  const Stretch stretch = narrowStretchAround(text, at);
  return isNumber(stretch.begin, stretch.end);
}

// True when splitting `text` at byte `at`, into pieces that start at `from` and end at `to`, would
// leave digits that look like a number of their own, as in "COVID-" + "19".
inline bool splitsNumberFromWord(const char* text, const size_t from, const size_t at, const size_t to) {
  const auto* const start = reinterpret_cast<const unsigned char*>(text);
  const Stretch stretch = narrowStretchAround(text, at);
  if (stretch.begin == stretch.end || isNumber(stretch.begin, stretch.end)) return false;
  return isNumber(std::max(stretch.begin, start + from), start + at) ||
         isNumber(start + at, std::min(stretch.end, start + to));
}

struct Run {
  const char* text;
  uint16_t length;  // bytes
  RunType type;
  uint32_t firstCp;
  uint32_t lastCp;
  // Kept by nextRun() between calls: the ends of the current number, and of its part set one
  // character at a time.
  const unsigned char* numberEnd = nullptr;
  const unsigned char* singlesEnd = nullptr;

  // Length along the line, or 0 for the font's own advance. Characters side by side and symbols
  // take one em, whatever the font's own width.
  int cell(const int em) const {
    if (type == RunType::Rotated) return 0;
    if (type == RunType::Upright && isSeparator(firstCp)) return em / 2;
    return type == RunType::TateChuYoko || isUprightSymbol(firstCp) || isNarrow(firstCp) ? em : 0;
  }
};

// Reads one piece of a number. `p` is just past its first character, run.firstCp.
inline void nextNumberRun(const unsigned char*& p, Run& run) {
  const uint32_t cp = run.firstCp;
  const auto* const start = reinterpret_cast<const unsigned char*>(run.text);
  const auto* const end = run.numberEnd;
  run.type = isDigit(cp) || isUprightSign(cp) ? RunType::Upright : RunType::Rotated;
  if (start < run.singlesEnd) return;
  const auto* pairEnd = p;
  if (isDigit(cp)) {
    // "2026" and "10,000" are set one character at a time, "26" and "5G" side by side.
    while (pairEnd < end &&
           (isDigit(*pairEnd) || (isSeparator(*pairEnd) && pairEnd + 1 < end && isDigit(pairEnd[1])))) {
      ++pairEnd;
    }
    if (pairEnd == p && p < end && isLatinCapital(*p)) ++pairEnd;
    // A separator makes at least three characters.
    if (pairEnd - start > 2) run.singlesEnd = pairEnd;
  } else if (isMark(cp)) {
    while (pairEnd < end && isMark(*pairEnd)) ++pairEnd;
    if (pairEnd - start > 2) run.singlesEnd = pairEnd;
  } else if (cp == 0x00B0 && p < end && isLatinLetter(*p)) {
    ++pairEnd;
  }
  if (start < run.singlesEnd || (pairEnd == p && !isDigit(cp))) return;
  run.type = RunType::TateChuYoko;
  if (pairEnd > p) run.lastCp = pairEnd[-1];
  p = pairEnd;
}

// Reads the run starting at `text` and advances past it. Returns false at the end. Use a new Run
// for each string.
inline bool nextRun(const char*& text, Run& run) {
  const auto* p = reinterpret_cast<const unsigned char*>(text);
  if (*p == 0) return false;
  const bool combined = *text == COMBINE_MARK;
  if (combined) ++p;
  const auto* const start = p;
  run.text = reinterpret_cast<const char*>(p);
  run.firstCp = run.lastCp = utf8NextCodepoint(&p);
  if (combined) {
    run.type = RunType::TateChuYoko;
    while (*p) run.lastCp = utf8NextCodepoint(&p);
  } else if (start < run.numberEnd) {
    nextNumberRun(p, run);
  } else if (isUpright(run.firstCp)) {
    run.type = RunType::Upright;
  } else {
    // Digits beside other half-width text belong to it, so the whole stretch decides.
    const bool narrow = isNarrow(run.firstCp);
    const auto* const second = p;
    bool onlyMarks = isMark(run.firstCp);
    while (*p) {
      const auto* next = p;
      const uint32_t cp = utf8NextCodepoint(&next);
      // A combining mark belongs to the letter before it.
      if (isUpright(cp) || (isNarrow(cp) != narrow && !utf8IsCombiningMark(cp))) break;
      onlyMarks = onlyMarks && isMark(cp);
      run.lastCp = cp;
      p = next;
    }
    run.type = onlyMarks && p - start == 2 ? RunType::TateChuYoko : RunType::Rotated;
    if (narrow && isNumber(start, p)) {
      run.numberEnd = p;
      run.lastCp = run.firstCp;
      p = second;
      nextNumberRun(p, run);
    }
  }
  text = reinterpret_cast<const char*>(p);
  run.length = static_cast<uint16_t>(text - run.text);
  return true;
}

}  // namespace verticalText
