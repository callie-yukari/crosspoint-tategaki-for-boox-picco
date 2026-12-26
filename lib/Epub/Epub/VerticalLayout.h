#pragma once

#include <algorithm>
#include <string>
#include <utility>

#include "../../GfxRenderer/VerticalText.h"
#include "Page.h"
#include "ReaderRenderSpec.h"
#include "css/CssStyle.h"

// Vertical (tategaki) layout: the ordinary line layout runs in a frame turned 90 degrees
// clockwise, where x runs down the page and y from its right edge to the left. These
// helpers convert what is given or needed in screen directions.
namespace verticalLayout {

// Auto: books that turn pages right to left in a language that is set vertically.
inline bool isVerticalBook(const WritingMode mode, const bool pageProgressionRtl, const std::string& language) {
  if (mode != WritingMode::Auto) return mode == WritingMode::Vertical;
  std::string primary = language.substr(0, language.find_first_of("-_"));
  std::transform(primary.begin(), primary.end(), primary.begin(),
                 [](const char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c + 32) : c; });
  return pageProgressionRtl && (primary == "ja" || primary == "jpn" || primary == "zh" || primary == "zho");
}

// A book made for vertical reading names its margins, padding and borders by screen side.
// Call after the cascade: the border flags in `defined` keep their old sides.
inline void turnBoxSides(CssStyle& style) {
  const auto turn = [](auto& top, auto& right, auto& bottom, auto& left) {
    // The line starts at the top (new left); the first line is at the right (new top).
    auto oldTop = top;
    top = right;
    right = bottom;
    bottom = left;
    left = oldTop;
  };
  turn(style.marginTop, style.marginRight, style.marginBottom, style.marginLeft);
  turn(style.paddingTop, style.paddingRight, style.paddingBottom, style.paddingLeft);
  turn(style.borderTop, style.borderRight, style.borderBottom, style.borderLeft);
  auto& defined = style.defined;
  const uint16_t margins[] = {defined.marginRight, defined.marginBottom, defined.marginLeft, defined.marginTop};
  defined.marginTop = margins[0];
  defined.marginRight = margins[1];
  defined.marginBottom = margins[2];
  defined.marginLeft = margins[3];
  const uint16_t paddings[] = {defined.paddingRight, defined.paddingBottom, defined.paddingLeft, defined.paddingTop};
  defined.paddingTop = paddings[0];
  defined.paddingRight = paddings[1];
  defined.paddingBottom = paddings[2];
  defined.paddingLeft = paddings[3];
}

inline void swapImageAxes(CssStyle& style) {
  std::swap(style.imageWidth, style.imageHeight);
  const bool width = style.defined.imageWidth;
  style.defined.imageWidth = style.defined.imageHeight;
  style.defined.imageHeight = width;
}

// Marks a laid-out page as vertical and puts its links in screen coordinates.
inline void finishPage(Page& page, const uint16_t width) {
  page.verticalWidth = width;
  for (PageLink& link : page.links) {
    const auto box = verticalText::toScreen({link.x, link.y, link.width, link.height}, width);
    link.x = static_cast<int16_t>(box.x);
    link.y = static_cast<int16_t>(box.y);
    link.width = static_cast<int16_t>(box.width);
    link.height = static_cast<int16_t>(box.height);
  }
}

}  // namespace verticalLayout
