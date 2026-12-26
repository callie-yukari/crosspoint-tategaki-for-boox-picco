"""Check page turns in vertical books: touch is mirrored, buttons only when their setting is on.

Run: python3 test/test_vertical_page_turn.py (requires a C++20 compiler).
"""

from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
reader = (ROOT / "src/activities/reader/ReaderUtils.h").read_text()
turns = reader[reader.index("struct PageTurnResult {"):reader.index("// Tap in the center third of the screen")]
gestures = reader[reader.index("inline bool gestureAllowsSwipe("):reader.index("inline bool isRtlBookLanguage(")]

# The reader's own calls, so that the test also covers what it passes to them.
activity = (ROOT / "src/activities/reader/EpubReaderActivity.cpp").read_text()
touch_start = activity.index("  const auto touch =")
touch_call = activity[touch_start:activity.index(";", touch_start) + 1]
buttons_start = activity.index("  auto [prevTriggered, nextTriggered, fromTilt] =")
buttons_call = activity[buttons_start:activity.index("  if (!prevTriggered && !nextTriggered)", buttons_start)]

harness = r"""
#include <cassert>
#include <cstdint>
#include <string>
#include <utility>

enum class HomeButtonAction { None, NextPage };

struct GfxRenderer {
  int getScreenWidth() const { return 300; }
  int getScreenHeight() const { return 600; }
};

struct MappedInputManager {
  enum class Button { None, PageBack, PageForward, Left, Right };
  enum class SwipeDir { None, Left, Right, Up, Down };
  Button pressed = Button::None;
  SwipeDir swipe = SwipeDir::None;
  int tapX = -1;
  bool hasTouch() const { return true; }
  bool wasPressed(Button button) const { return button == pressed; }
  bool wasReleased(Button button) const { return button == pressed; }
  bool wasLongPressed(Button, unsigned long) const { return false; }
  bool wasPowerSingleClick() const { return false; }
  HomeButtonAction homeButtonAction() const { return HomeButtonAction::None; }
  SwipeDir wasSwipe() const { return swipe; }
  bool wasScreenTapped(int& x, int& y) const {
    x = tapX;
    y = 20;
    return tapX >= 0;
  }
};

struct CrossPointSettings {
  enum { TAP_AND_SWIPE, TAP_ONLY, SWIPE_ONLY, INVERTED_TAP };
  enum { OFF, CHAPTER_SKIP };
  enum { READER_MENU_OFF, READER_MENU_TAP };
  enum SHORT_PWRBTN { IGNORE, PAGE_TURN };
  enum SIDE_BUTTON_LAYOUT { PREV_NEXT, NEXT_PREV, SIDE_BUTTONS_DISABLED, NEXT_NEXT, PREV_PREV };
  uint8_t longPressButtonBehavior = OFF;
  uint8_t tiltPageTurn = 1;
  uint8_t shortPwrBtn = IGNORE;
  uint8_t sideButtonLayout = PREV_NEXT;
  uint8_t frontButtonReverseVertical = 0;
  uint8_t sideButtonReverseVertical = 0;
  uint8_t touchReaderControls = 1;
  uint8_t showReaderMenu = READER_MENU_TAP;
  uint8_t pageTurnGesture = TAP_AND_SWIPE;
  uint8_t previousPageGesture = TAP_AND_SWIPE;
} SETTINGS;

struct {
  bool forward = false;
  bool back = false;
  bool wasTiltedForward() const { return forward; }
  bool wasTiltedBack() const { return back; }
} halTiltSensor;

struct {
  unsigned long lastTouchHeldMs() const { return 0; }
} gpio;

namespace ReaderUtils {
constexpr unsigned long SKIP_HOLD_MS = 700;
struct FrontButtons {
  MappedInputManager::Button previous, next;
};
FrontButtons getFrontPageTurnButtons(const MappedInputManager&) {
  return {MappedInputManager::Button::Left, MappedInputManager::Button::Right};
}
bool isRtlBookLanguage(const std::string&) { return false; }
""" + gestures + turns + r"""
}

struct {
  std::string getLanguage() const { return "ja"; }
} book;

// 1 for the next page, -1 for the previous one, 0 for neither.
int turn(const MappedInputManager& mappedInput, const bool vertical) {
  const GfxRenderer renderer;
  const auto* epub = &book;
""" + touch_call + "\n" + buttons_call + r"""
  (void)fromTilt;
  return nextTriggered - prevTriggered;
}

int main() {
  using Button = MappedInputManager::Button;
  using SwipeDir = MappedInputManager::SwipeDir;

  for (const bool vertical : {false, true}) {
    for (const auto behavior : {CrossPointSettings::OFF, CrossPointSettings::CHAPTER_SKIP}) {
      SETTINGS.longPressButtonBehavior = behavior;
      for (const uint8_t frontReversed : {0, 1}) {
        for (const uint8_t sideReversed : {0, 1}) {
          SETTINGS.frontButtonReverseVertical = frontReversed;
          SETTINGS.sideButtonReverseVertical = sideReversed;
          const int side = vertical && sideReversed ? -1 : 1;
          const int front = vertical && frontReversed ? -1 : 1;
          assert(turn({.pressed = Button::PageForward}, vertical) == side);
          assert(turn({.pressed = Button::PageBack}, vertical) == -side);
          assert(turn({.pressed = Button::Right}, vertical) == front);
          assert(turn({.pressed = Button::Left}, vertical) == -front);
        }
      }
    }

    // Both side keys set to one direction keep it; Next/Prev is reversed like Prev/Next.
    SETTINGS.sideButtonLayout = CrossPointSettings::NEXT_NEXT;
    assert(turn({.pressed = Button::PageForward}, vertical) == 1);
    SETTINGS.sideButtonLayout = CrossPointSettings::PREV_PREV;
    assert(turn({.pressed = Button::PageBack}, vertical) == -1);
    SETTINGS.sideButtonLayout = CrossPointSettings::NEXT_PREV;
    assert(turn({.pressed = Button::PageForward}, vertical) == (vertical ? -1 : 1));
    SETTINGS.sideButtonLayout = CrossPointSettings::PREV_NEXT;

    halTiltSensor.forward = true;
    assert(turn({}, vertical) == 1);
    halTiltSensor.forward = false;
    halTiltSensor.back = true;
    assert(turn({}, vertical) == -1);
    halTiltSensor.back = false;

    const int right = vertical ? -1 : 1;
    assert(turn({.tapX = 290}, vertical) == right);
    assert(turn({.tapX = 10}, vertical) == -right);
    assert(turn({.swipe = SwipeDir::Left}, vertical) == right);
    assert(turn({.swipe = SwipeDir::Right}, vertical) == -right);
  }
  return 0;
}
"""

with tempfile.TemporaryDirectory() as directory:
    source = Path(directory) / "vertical_page_turn.cpp"
    binary = Path(directory) / "vertical_page_turn"
    source.write_text(harness)
    subprocess.run(
        ["c++", "-std=c++20", "-Wall", "-Werror", "-Wno-missing-field-initializers", str(source), "-o", str(binary)],
        check=True,
    )
    subprocess.run([str(binary)], check=True)

defaults = (ROOT / "src/CrossPointSettings.h").read_text()
for field in ("frontButtonReverseVertical", "sideButtonReverseVertical"):
    assert f"uint8_t {field} = 0;" in defaults, f"{field} must be off by default"
print("vertical page turn: ok")
