#include "CjkBreaks.h"

#include <Utf8.h>

#include "../../GfxRenderer/VerticalText.h"
#include "TokenBoundary.h"

namespace CjkBreaks {

// The Japanese line breaking classes (JLREQ, JIS X 4051) that the switches below lack.
namespace {
bool isJapaneseLineStartProhibited(const uint32_t cp) {
  switch (cp) {
    case 0x3005:  // 々
    case 0x303B:  // 〻
    case 0x301C:  // 〜
    case 0x301F:  // 〟
    case 0x309D:  // ゝ
    case 0x309E:  // ゞ
    case 0x30A0:  // ゠
    case 0x30FB:  // ・
    case 0x30FC:  // ー
    case 0x30FD:  // ヽ
    case 0x30FE:  // ヾ
    case 0x203C:  // ‼
    case 0x2047:  // ⁇
    case 0x2048:  // ⁈
    case 0x2049:  // ⁉
    case 0x00B0:  // °
    case 0x2030:  // ‰
    case 0x2032:  // ′
    case 0x2033:  // ″
    case 0x2103:  // ℃
    case 0xFF05:  // ％
    case 0xFF5E:  // ～
    case 0xFF60:  // ｠
    case 0xFF61:  // ｡
    case 0xFF64:  // ､
    case 0xFF65:  // ･
    case 0xFF70:  // ｰ
    case 0xFF9E:  // ﾞ
    case 0xFF9F:  // ﾟ
      return true;
    default:
      return verticalText::isSmallKana(cp);
  }
}

bool isJapaneseLineEndProhibited(const uint32_t cp) {
  switch (cp) {
    case 0x301D:  // 〝
    case 0xFF5F:  // ｟
    case 0x0024:  // $
    case 0x00A3:  // £
    case 0x00A5:  // ¥
    case 0x20AC:  // €
    case 0x2116:  // №
    case 0x3012:  // 〒
    case 0xFFE5:  // ￥
      return true;
    default:
      return false;
  }
}

// Doubled dashes and ellipses stay together.
bool isInseparablePair(const uint32_t left, const uint32_t right) {
  return left == right &&
         (left == 0x2014 || left == 0x2015 || left == 0x2025 || left == 0x2026 || (left >= 0x3033 && left <= 0x3035));
}
}  // namespace

bool isNoBreakBeforeCjkPunctuation(const uint32_t cp) {
  if (TokenBoundary::allowsBreakAfterExplicitHyphen(cp)) {
    return true;
  }
  switch (cp) {
    case '.':
    case ',':
    case ':':
    case ';':
    case '!':
    case '?':
    case ')':
    case ']':
    case '}':
    case 0x00BB:  // »
    case 0x2019:  // ’
    case 0x201D:  // ”
    case 0x203A:  // ›
    case 0x3001:  // 、
    case 0x3002:  // 。
    case 0x3009:  // 〉
    case 0x300B:  // 》
    case 0x300D:  // 」
    case 0x300F:  // 』
    case 0x3011:  // 】
    case 0x3015:  // 〕
    case 0x3017:  // 〗
    case 0x3019:  // 〙
    case 0x301B:  // 〛
    case 0xFF01:  // ！
    case 0xFF09:  // ）
    case 0xFF0C:  // ，
    case 0xFF0E:  // ．
    case 0xFF1A:  // ：
    case 0xFF1B:  // ；
    case 0xFF1F:  // ？
    case 0xFF3D:  // ］
    case 0xFF5D:  // ｝
      return true;
    default:
      return isJapaneseLineStartProhibited(cp);
  }
}

bool isNoBreakAfterCjkPunctuation(const uint32_t cp) {
  switch (cp) {
    case '(':
    case '[':
    case '{':
    case 0x00AB:  // «
    case 0x2018:  // ‘
    case 0x201C:  // “
    case 0x2039:  // ‹
    case 0x3008:  // 〈
    case 0x300A:  // 《
    case 0x300C:  // 「
    case 0x300E:  // 『
    case 0x3010:  // 【
    case 0x3014:  // 〔
    case 0x3016:  // 〖
    case 0x3018:  // 〘
    case 0x301A:  // 〚
    case 0xFF08:  // （
    case 0xFF3B:  // ［
    case 0xFF5B:  // ｛
      return true;
    default:
      return isJapaneseLineEndProhibited(cp);
  }
}

bool boundaryAllowsBreak(const uint32_t leftCp, const uint32_t rightCp) {
  if (isInseparablePair(leftCp, rightCp)) return false;
  if (TokenBoundary::allowsBreakAfterExplicitHyphen(leftCp)) {
    return !isNoBreakBeforeCjkPunctuation(rightCp);
  }
  if (!utf8IsCjkBreakable(leftCp) && !utf8IsCjkBreakable(rightCp)) return false;
  if (isNoBreakAfterCjkPunctuation(leftCp) || isNoBreakBeforeCjkPunctuation(rightCp)) return false;
  if (utf8IsCombiningMark(rightCp)) return false;
  return true;
}

// Korean separates words with spaces, so a boundary touching Hangul is not a gap-less break inside
// a line. hangulLineEndBreaks() still lets a Hangul word split there at a line end.
bool hasBreakOpportunityBetween(const uint32_t leftCp, const uint32_t rightCp) {
  if (TokenBoundary::allowsBreakAfterExplicitHyphen(leftCp)) {
    return boundaryAllowsBreak(leftCp, rightCp);
  }
  if (utf8IsHangul(leftCp) || utf8IsHangul(rightCp)) return false;
  return boundaryAllowsBreak(leftCp, rightCp);
}

std::vector<size_t> characterBreakByteOffsets(const std::string& text) {
  const auto* ptr = reinterpret_cast<const unsigned char*>(text.c_str());
  const auto* const start = ptr;
  uint32_t previous = utf8NextCodepoint(&ptr);
  if (previous == 0) return {};
  bool hasCjkBreakable = utf8IsCjkBreakable(previous);
  // Count first so words without accepted boundaries need no storage.
  size_t boundaryCount = 0;

  while (*ptr) {
    const uint32_t current = utf8NextCodepoint(&ptr);
    if (current == 0) break;
    if (utf8IsCjkBreakable(current)) {
      hasCjkBreakable = true;
    }
    if (hasBreakOpportunityBetween(previous, current)) {
      ++boundaryCount;
    }
    previous = current;
  }

  if (!hasCjkBreakable || boundaryCount == 0) return {};

  std::vector<size_t> allowedOffsets;
  allowedOffsets.reserve(boundaryCount);
  ptr = start;
  previous = utf8NextCodepoint(&ptr);
  while (*ptr) {
    const size_t offset = static_cast<size_t>(ptr - start);
    const uint32_t current = utf8NextCodepoint(&ptr);
    if (current == 0) break;
    if (hasBreakOpportunityBetween(previous, current)) {
      allowedOffsets.push_back(offset);
    }
    previous = current;
  }
  return allowedOffsets;
}

}  // namespace CjkBreaks
