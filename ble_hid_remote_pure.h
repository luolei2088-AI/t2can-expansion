#pragma once
#include <stddef.h>
#include <stdint.h>

// Pure, host-testable BLE HID (HOGP 0x1812) parser and matcher for Xiaomi
// Remote Control 2 (VID 0x2717, PID 0x32B8, Report ID 1 = 3 x uint16_t LE
// Keyboard Usage Page 0x07 array) and standard HID keyboard/consumer remotes.

static constexpr uint8_t BLE_HID_KEY_BIT_LEFT = 0x01;
static constexpr uint8_t BLE_HID_KEY_BIT_RIGHT = 0x02;
static constexpr uint8_t BLE_HID_KEY_BIT_OK = 0x04;

// HID Usage Page 0x07 (Keyboard/Keypad)
static constexpr uint16_t BLE_HID_USAGE_KB_ENTER = 0x0028;
static constexpr uint16_t BLE_HID_USAGE_KB_RIGHT = 0x004F;
static constexpr uint16_t BLE_HID_USAGE_KB_LEFT = 0x0050;
static constexpr uint16_t BLE_HID_USAGE_KB_KP_ENTER = 0x0058;

// HID Usage Page 0x0C (Consumer Control) fallback codes for 2-byte reports
static constexpr uint16_t BLE_HID_USAGE_CONS_MENU_PICK = 0x0041;
static constexpr uint16_t BLE_HID_USAGE_CONS_MENU_LEFT = 0x0044;
static constexpr uint16_t BLE_HID_USAGE_CONS_MENU_RIGHT = 0x0045;

struct BleHidRemoteEventPure {
  bool parsed;
  bool ambiguous;
  uint8_t currentMask;
  uint8_t risingMask;
};

static inline uint8_t bleHidMapKeyboardUsagePure(uint16_t usage) {
  if (usage == BLE_HID_USAGE_KB_LEFT) return BLE_HID_KEY_BIT_LEFT;
  if (usage == BLE_HID_USAGE_KB_RIGHT) return BLE_HID_KEY_BIT_RIGHT;
  if (usage == BLE_HID_USAGE_KB_ENTER || usage == BLE_HID_USAGE_KB_KP_ENTER) {
    return BLE_HID_KEY_BIT_OK;
  }
  return 0;
}

static inline uint8_t bleHidMapConsumerOrKbUsagePure(uint16_t usage) {
  const uint8_t kb = bleHidMapKeyboardUsagePure(usage);
  if (kb) return kb;
  if (usage == BLE_HID_USAGE_CONS_MENU_LEFT) return BLE_HID_KEY_BIT_LEFT;
  if (usage == BLE_HID_USAGE_CONS_MENU_RIGHT) return BLE_HID_KEY_BIT_RIGHT;
  if (usage == BLE_HID_USAGE_CONS_MENU_PICK) return BLE_HID_KEY_BIT_OK;
  return 0;
}

static inline BleHidRemoteEventPure bleHidParseRemoteEventPure(
    const uint8_t *data, size_t len, uint8_t prevMask) {
  BleHidRemoteEventPure ev = {false, false, prevMask, 0};
  if (!data || len == 0 || len > 8) {
    return ev;
  }

  uint8_t mask = 0;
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
  const uint8_t rising = (uint8_t)(mask & (uint8_t)(~prevMask));
  if (rising && (rising & (uint8_t)(rising - 1u)) != 0) {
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
