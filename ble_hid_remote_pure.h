#pragma once
#include <stddef.h>
#include <stdint.h>

// Pure, host-testable BLE HID (HOGP 0x1812) parser and matcher for Xiaomi
// Remote Control 2 (VID 0x2717, PID 0x32B8, Report ID 1 = 3 x uint16_t LE
// Keyboard Usage Page 0x07 array) and standard HID keyboard/consumer remotes.

static constexpr uint16_t BLE_HID_KEY_BIT_LEFT = (1u << 0);
static constexpr uint16_t BLE_HID_KEY_BIT_RIGHT = (1u << 1);
static constexpr uint16_t BLE_HID_KEY_BIT_OK = (1u << 2);
static constexpr uint16_t BLE_HID_KEY_BIT_UP = (1u << 3);
static constexpr uint16_t BLE_HID_KEY_BIT_DOWN = (1u << 4);
static constexpr uint16_t BLE_HID_KEY_BIT_POWER = (1u << 5);
static constexpr uint16_t BLE_HID_KEY_BIT_VOICE = (1u << 6);
static constexpr uint16_t BLE_HID_KEY_BIT_BACK = (1u << 7);
static constexpr uint16_t BLE_HID_KEY_BIT_VOL_UP = (1u << 8);
static constexpr uint16_t BLE_HID_KEY_BIT_VOL_DOWN = (1u << 9);
static constexpr uint16_t BLE_HID_KEY_BIT_HOME = (1u << 10);
static constexpr uint16_t BLE_HID_KEY_BIT_MENU = (1u << 11);
static constexpr uint16_t BLE_HID_KEY_BIT_TV = (1u << 12);

static constexpr uint8_t BLE_HID_KEY_LEFT = 0;
static constexpr uint8_t BLE_HID_KEY_RIGHT = 1;
static constexpr uint8_t BLE_HID_KEY_OK = 2;
static constexpr uint8_t BLE_HID_KEY_UP = 3;
static constexpr uint8_t BLE_HID_KEY_DOWN = 4;
static constexpr uint8_t BLE_HID_KEY_POWER = 5;
static constexpr uint8_t BLE_HID_KEY_VOICE = 6;
static constexpr uint8_t BLE_HID_KEY_BACK = 7;
static constexpr uint8_t BLE_HID_KEY_VOL_UP = 8;
static constexpr uint8_t BLE_HID_KEY_VOL_DOWN = 9;
static constexpr uint8_t BLE_HID_KEY_HOME = 10;
static constexpr uint8_t BLE_HID_KEY_MENU = 11;
static constexpr uint8_t BLE_HID_KEY_TV = 12;
static constexpr uint8_t BLE_HID_KEY_COUNT = 13;

static constexpr uint8_t BLE_HID_GESTURE_SINGLE = 0;
static constexpr uint8_t BLE_HID_GESTURE_DOUBLE = 1;
static constexpr uint8_t BLE_HID_GESTURE_LONG = 2;
static constexpr uint8_t BLE_HID_GESTURE_COUNT = 3;

static constexpr uint32_t BLE_HID_LONG_PRESS_MS = 600;
static constexpr uint32_t BLE_HID_DOUBLE_CLICK_GAP_MS = 320;

// HID Usage Page 0x07 (Keyboard/Keypad)
static constexpr uint16_t BLE_HID_USAGE_KB_ENTER = 0x0028;
static constexpr uint16_t BLE_HID_USAGE_KB_ESCAPE = 0x0029;
static constexpr uint16_t BLE_HID_USAGE_KB_BACKSPACE = 0x002A;
static constexpr uint16_t BLE_HID_USAGE_KB_HOME = 0x004A;
static constexpr uint16_t BLE_HID_USAGE_KB_RIGHT = 0x004F;
static constexpr uint16_t BLE_HID_USAGE_KB_LEFT = 0x0050;
static constexpr uint16_t BLE_HID_USAGE_KB_DOWN = 0x0051;
static constexpr uint16_t BLE_HID_USAGE_KB_UP = 0x0052;
static constexpr uint16_t BLE_HID_USAGE_KB_KP_ENTER = 0x0058;
static constexpr uint16_t BLE_HID_USAGE_KB_APP = 0x0065;
static constexpr uint16_t BLE_HID_USAGE_KB_POWER = 0x0066;
static constexpr uint16_t BLE_HID_USAGE_KB_MENU = 0x0076;
static constexpr uint16_t BLE_HID_USAGE_KB_VOL_UP = 0x0080;
static constexpr uint16_t BLE_HID_USAGE_KB_VOL_DOWN = 0x0081;

// HID Usage Page 0x0C (Consumer Control) codes
static constexpr uint16_t BLE_HID_USAGE_CONS_POWER = 0x0030;
static constexpr uint16_t BLE_HID_USAGE_CONS_MENU = 0x0040;
static constexpr uint16_t BLE_HID_USAGE_CONS_MENU_PICK = 0x0041;
static constexpr uint16_t BLE_HID_USAGE_CONS_MENU_UP = 0x0042;
static constexpr uint16_t BLE_HID_USAGE_CONS_MENU_DOWN = 0x0043;
static constexpr uint16_t BLE_HID_USAGE_CONS_MENU_LEFT = 0x0044;
static constexpr uint16_t BLE_HID_USAGE_CONS_MENU_RIGHT = 0x0045;
static constexpr uint16_t BLE_HID_USAGE_CONS_MEDIA_TV = 0x0089;
static constexpr uint16_t BLE_HID_USAGE_CONS_MEDIA_CABLE = 0x009B;
static constexpr uint16_t BLE_HID_USAGE_CONS_VOICE = 0x00CF;
static constexpr uint16_t BLE_HID_USAGE_CONS_VOL_UP = 0x00E9;
static constexpr uint16_t BLE_HID_USAGE_CONS_VOL_DOWN = 0x00EA;
static constexpr uint16_t BLE_HID_USAGE_CONS_AC_SEARCH = 0x0221;
static constexpr uint16_t BLE_HID_USAGE_CONS_AC_HOME = 0x0223;
static constexpr uint16_t BLE_HID_USAGE_CONS_AC_BACK = 0x0224;

struct BleHidRemoteEventPure {
  bool parsed;
  bool ambiguous;
  uint16_t currentMask;
  uint16_t risingMask;
};

static inline uint16_t bleHidMapKeyboardUsagePure(uint16_t usage) {
  if (usage == BLE_HID_USAGE_KB_LEFT) return BLE_HID_KEY_BIT_LEFT;
  if (usage == BLE_HID_USAGE_KB_RIGHT) return BLE_HID_KEY_BIT_RIGHT;
  if (usage == BLE_HID_USAGE_KB_ENTER || usage == BLE_HID_USAGE_KB_KP_ENTER) {
    return BLE_HID_KEY_BIT_OK;
  }
  if (usage == BLE_HID_USAGE_KB_UP) return BLE_HID_KEY_BIT_UP;
  if (usage == BLE_HID_USAGE_KB_DOWN) return BLE_HID_KEY_BIT_DOWN;
  if (usage == BLE_HID_USAGE_KB_POWER) return BLE_HID_KEY_BIT_POWER;
  if (usage == BLE_HID_USAGE_KB_ESCAPE || usage == BLE_HID_USAGE_KB_BACKSPACE) {
    return BLE_HID_KEY_BIT_BACK;
  }
  if (usage == BLE_HID_USAGE_KB_VOL_UP) return BLE_HID_KEY_BIT_VOL_UP;
  if (usage == BLE_HID_USAGE_KB_VOL_DOWN) return BLE_HID_KEY_BIT_VOL_DOWN;
  if (usage == BLE_HID_USAGE_KB_HOME) return BLE_HID_KEY_BIT_HOME;
  if (usage == BLE_HID_USAGE_KB_MENU || usage == BLE_HID_USAGE_KB_APP) {
    return BLE_HID_KEY_BIT_MENU;
  }
  return 0;
}

static inline uint16_t bleHidMapConsumerOrKbUsagePure(uint16_t usage) {
  const uint16_t kb = bleHidMapKeyboardUsagePure(usage);
  if (kb) return kb;
  if (usage == BLE_HID_USAGE_CONS_MENU_LEFT) return BLE_HID_KEY_BIT_LEFT;
  if (usage == BLE_HID_USAGE_CONS_MENU_RIGHT) return BLE_HID_KEY_BIT_RIGHT;
  if (usage == BLE_HID_USAGE_CONS_MENU_PICK) return BLE_HID_KEY_BIT_OK;
  if (usage == BLE_HID_USAGE_CONS_MENU_UP) return BLE_HID_KEY_BIT_UP;
  if (usage == BLE_HID_USAGE_CONS_MENU_DOWN) return BLE_HID_KEY_BIT_DOWN;
  if (usage == BLE_HID_USAGE_CONS_POWER) return BLE_HID_KEY_BIT_POWER;
  if (usage == BLE_HID_USAGE_CONS_VOICE || usage == BLE_HID_USAGE_CONS_AC_SEARCH) {
    return BLE_HID_KEY_BIT_VOICE;
  }
  if (usage == BLE_HID_USAGE_CONS_AC_BACK) return BLE_HID_KEY_BIT_BACK;
  if (usage == BLE_HID_USAGE_CONS_VOL_UP) return BLE_HID_KEY_BIT_VOL_UP;
  if (usage == BLE_HID_USAGE_CONS_VOL_DOWN) return BLE_HID_KEY_BIT_VOL_DOWN;
  if (usage == BLE_HID_USAGE_CONS_AC_HOME) return BLE_HID_KEY_BIT_HOME;
  if (usage == BLE_HID_USAGE_CONS_MENU) return BLE_HID_KEY_BIT_MENU;
  if (usage == BLE_HID_USAGE_CONS_MEDIA_TV || usage == BLE_HID_USAGE_CONS_MEDIA_CABLE) {
    return BLE_HID_KEY_BIT_TV;
  }
  return 0;
}

static inline BleHidRemoteEventPure bleHidParseRemoteEventPure(
    const uint8_t *data, size_t len, uint16_t prevMask) {
  BleHidRemoteEventPure ev = {false, false, prevMask, 0};
  if (!data || len == 0 || len > 8) {
    return ev;
  }

  uint16_t mask = 0;
  if (len == 6) {
    // Xiaomi Remote 2 Report ID 1: 3 x 16-bit LE Keyboard Usage Page 0x07
    for (size_t i = 0; i < 6; i += 2) {
      const uint16_t usage = (uint16_t)data[i] | ((uint16_t)data[i + 1] << 8);
      mask |= bleHidMapKeyboardUsagePure(usage);
    }
    ev.parsed = true;
  } else if (len == 7 && data[0] == 0x01) {
    // Report-ID-prefixed 6-byte Xiaomi report
    for (size_t i = 1; i < 7; i += 2) {
      const uint16_t usage = (uint16_t)data[i] | ((uint16_t)data[i + 1] << 8);
      mask |= bleHidMapKeyboardUsagePure(usage);
    }
    ev.parsed = true;
  } else if (len == 8 && data[1] == 0x00) {
    // Standard 8-byte boot/input HID Keyboard report: [mod, reserved, k0..k5]
    for (size_t i = 2; i < 8; ++i) {
      mask |= bleHidMapKeyboardUsagePure((uint16_t)data[i]);
    }
    ev.parsed = true;
  } else if (len == 2) {
    // Single 16-bit LE usage (Keyboard or Consumer Control)
    const uint16_t usage = (uint16_t)data[0] | ((uint16_t)data[1] << 8);
    mask |= bleHidMapConsumerOrKbUsagePure(usage);
    ev.parsed = true;
  } else {
    return ev;
  }

  ev.currentMask = mask;
  const uint16_t rising = (uint16_t)(mask & (uint16_t)(~prevMask));
  if (rising && (rising & (uint16_t)(rising - 1u)) != 0) {
    ev.ambiguous = true;
    ev.risingMask = 0;
  } else {
    ev.risingMask = rising;
  }
  return ev;
}

static inline char bleHidAsciiLowerPure(char c) {
  return (c >= 'A' && c <= 'Z') ? (char)(c - 'A' + 'a') : c;
}

static inline bool bleHidContainsAsciiCaseInsensitivePure(const char *haystack,
                                                          const char *needle) {
  if (!haystack || !needle || !needle[0]) return false;
  for (size_t i = 0; haystack[i]; ++i) {
    size_t j = 0;
    while (needle[j] && haystack[i + j] &&
           bleHidAsciiLowerPure(haystack[i + j]) ==
               bleHidAsciiLowerPure(needle[j])) {
      ++j;
    }
    if (!needle[j]) return true;
  }
  return false;
}

static inline bool bleHidContainsExactPure(const char *haystack,
                                           const char *needle) {
  if (!haystack || !needle || !needle[0]) return false;
  for (size_t i = 0; haystack[i]; ++i) {
    size_t j = 0;
    while (needle[j] && haystack[i + j] == needle[j]) {
      ++j;
    }
    if (!needle[j]) return true;
  }
  return false;
}

static inline bool bleHidNameMatchesXiaomiRemotePure(const char *name) {
  if (!name || !name[0]) return false;
  return bleHidContainsAsciiCaseInsensitivePure(name, "mi rc") ||
         bleHidContainsAsciiCaseInsensitivePure(name, "xiaomi") ||
         bleHidContainsAsciiCaseInsensitivePure(name, "xmrm") ||
         bleHidContainsAsciiCaseInsensitivePure(name, "miom") ||
         bleHidContainsExactPure(name, "\xE5\xB0\x8F\xE7\xB1\xB3");
}

static inline bool bleHidAppearanceMatchesRemotePure(uint16_t appearance) {
  return appearance == 0x0180 || appearance == 0x03C0 ||
         appearance == 0x03C1 || appearance == 0x03C4;
}

static inline void bleHidCopyUtf8SafePure(char *dst, size_t dstSize,
                                           const char *src) {
  if (!dst || dstSize == 0) return;
  if (!src) {
    dst[0] = '\0';
    return;
  }
  size_t len = 0;
  while (src[len] && len + 1 < dstSize) {
    dst[len] = src[len];
    ++len;
  }
  // If src was truncated mid-UTF-8 multibyte sequence, back up past any
  // trailing continuation bytes (10xxxxxx) and the incomplete leading byte.
  if (src[len] != '\0' && len > 0) {
    size_t end = len;
    while (end > 0 && ((uint8_t)dst[end - 1] & 0xC0u) == 0x80u) {
      --end;
    }
    if (end > 0 && ((uint8_t)dst[end - 1] & 0xC0u) == 0xC0u) {
      const uint8_t lead = (uint8_t)dst[end - 1];
      size_t expected = 1;
      if ((lead & 0xE0u) == 0xC0u) expected = 2;
      else if ((lead & 0xF0u) == 0xE0u) expected = 3;
      else if ((lead & 0xF8u) == 0xF0u) expected = 4;
      if (len - (end - 1) < expected) {
        len = end - 1;
      }
    }
  }
  dst[len] = '\0';
}

struct BleHidGestureEventPure {
  bool fired;
  uint8_t keyIndex;
  uint8_t gesture;
};

struct BleHidKeyGestureStatePure {
  bool pressed;
  bool longFired;
  bool waitingSecond;
  bool immediateMode;
  uint32_t pressMs;
  uint32_t releaseMs;
};

struct BleHidGestureTrackerPure {
  BleHidKeyGestureStatePure keys[BLE_HID_KEY_COUNT];
  uint16_t doubleEnabledMask;
  uint16_t longEnabledMask;

  void reset() {
    for (uint8_t i = 0; i < BLE_HID_KEY_COUNT; ++i) {
      keys[i] = {false, false, false, false, 0, 0};
    }
  }

  void setEnabledMasks(uint16_t dblMask, uint16_t lngMask) {
    doubleEnabledMask = dblMask;
    longEnabledMask = lngMask;
  }

  // Feed a parsed HID key bitmask into the gesture tracker.
  // Returns at most one immediate event (zero-latency SINGLE or DOUBLE on 2nd press,
  // or SINGLE on release when only LONG is configured).
  BleHidGestureEventPure onReport(uint16_t currentMask, uint32_t nowMs,
                                  uint16_t prevMask, bool ambiguous) {
    BleHidGestureEventPure out = {false, 0, 0};
    if (ambiguous) {
      // Cancel any pending press/wait on ambiguous multi-key input without firing.
      reset();
      return out;
    }
    (void)prevMask;
    for (uint8_t i = 0; i < BLE_HID_KEY_COUNT; ++i) {
      const uint16_t bit = (uint16_t)(1u << i);
      const bool isDown = (currentMask & bit) != 0;
      const bool dblOn = (doubleEnabledMask & bit) != 0;
      const bool lngOn = (longEnabledMask & bit) != 0;
      BleHidKeyGestureStatePure &st = keys[i];

      if (isDown && !st.pressed) {
        if (st.waitingSecond && dblOn &&
            (uint32_t)(nowMs - st.releaseMs) < BLE_HID_DOUBLE_CLICK_GAP_MS) {
          st.pressed = true;
          st.waitingSecond = false;
          st.longFired = true;  // suppress release action
          st.immediateMode = false;
          if (!out.fired) out = {true, i, BLE_HID_GESTURE_DOUBLE};
        } else {
          st.pressed = true;
          st.waitingSecond = false;
          st.longFired = false;
          st.pressMs = nowMs;
          if (!dblOn && !lngOn) {
            st.immediateMode = true;
            st.longFired = true;
            if (!out.fired) out = {true, i, BLE_HID_GESTURE_SINGLE};
          } else {
            st.immediateMode = false;
          }
        }
      } else if (!isDown && st.pressed) {
        st.pressed = false;
        if (!st.longFired && !st.immediateMode) {
          if (dblOn) {
            st.waitingSecond = true;
            st.releaseMs = nowMs;
          } else {
            if (!out.fired) out = {true, i, BLE_HID_GESTURE_SINGLE};
          }
        }
        st.longFired = false;
        st.immediateMode = false;
      }
    }
    return out;
  }

  BleHidGestureEventPure tick(uint32_t nowMs) {
    for (uint8_t i = 0; i < BLE_HID_KEY_COUNT; ++i) {
      const uint16_t bit = (uint16_t)(1u << i);
      BleHidKeyGestureStatePure &st = keys[i];
      if (st.pressed && !st.longFired && !st.immediateMode &&
          (longEnabledMask & bit) != 0 &&
          (uint32_t)(nowMs - st.pressMs) >= BLE_HID_LONG_PRESS_MS) {
        st.longFired = true;
        st.waitingSecond = false;
        return {true, i, BLE_HID_GESTURE_LONG};
      }
      if (!st.pressed && st.waitingSecond &&
          (uint32_t)(nowMs - st.releaseMs) >= BLE_HID_DOUBLE_CLICK_GAP_MS) {
        st.waitingSecond = false;
        return {true, i, BLE_HID_GESTURE_SINGLE};
      }
    }
    return {false, 0, 0};
  }
};
