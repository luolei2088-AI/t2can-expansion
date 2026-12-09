#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include "../ble_hid_remote_pure.h"

static void testXiaomi6ByteReports() {
  uint8_t mask = 0;

  // Left Arrow (0x0050) in slot 0
  const uint8_t left0[6] = {0x50, 0x00, 0x00, 0x00, 0x00, 0x00};
  auto ev = bleHidParseRemoteEventPure(left0, sizeof(left0), mask);
  assert(ev.parsed && !ev.ambiguous);
  assert(ev.currentMask == BLE_HID_KEY_BIT_LEFT);
  assert(ev.risingMask == BLE_HID_KEY_BIT_LEFT);
  mask = ev.currentMask;

  // Held repeat suppresses rising edge
  ev = bleHidParseRemoteEventPure(left0, sizeof(left0), mask);
  assert(ev.parsed && !ev.ambiguous);
  assert(ev.currentMask == BLE_HID_KEY_BIT_LEFT);
  assert(ev.risingMask == 0);

  // Release (all zeros)
  const uint8_t release[6] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
  ev = bleHidParseRemoteEventPure(release, sizeof(release), mask);
  assert(ev.parsed && !ev.ambiguous);
  assert(ev.currentMask == 0);
  assert(ev.risingMask == 0);
  mask = ev.currentMask;

  // Left Arrow in slot 1 (bytes 2..3)
  const uint8_t left1[6] = {0x00, 0x00, 0x50, 0x00, 0x00, 0x00};
  ev = bleHidParseRemoteEventPure(left1, sizeof(left1), mask);
  assert(ev.parsed && !ev.ambiguous);
  assert(ev.risingMask == BLE_HID_KEY_BIT_LEFT);

  // Right Arrow (0x004F) in slot 2 (bytes 4..5)
  const uint8_t right2[6] = {0x00, 0x00, 0x00, 0x00, 0x4F, 0x00};
  ev = bleHidParseRemoteEventPure(right2, sizeof(right2), 0);
  assert(ev.parsed && !ev.ambiguous);
  assert(ev.currentMask == BLE_HID_KEY_BIT_RIGHT);
  assert(ev.risingMask == BLE_HID_KEY_BIT_RIGHT);

  // OK / Enter (0x0028) and Keypad Enter (0x0058)
  const uint8_t ok0[6] = {0x28, 0x00, 0x00, 0x00, 0x00, 0x00};
  ev = bleHidParseRemoteEventPure(ok0, sizeof(ok0), 0);
  assert(ev.parsed && !ev.ambiguous);
  assert(ev.risingMask == BLE_HID_KEY_BIT_OK);

  const uint8_t okKp[6] = {0x58, 0x00, 0x00, 0x00, 0x00, 0x00};
  ev = bleHidParseRemoteEventPure(okKp, sizeof(okKp), 0);
  assert(ev.parsed && !ev.ambiguous);
  assert(ev.risingMask == BLE_HID_KEY_BIT_OK);

  // Simultaneous Left + Right rising edge is marked ambiguous and suppressed
  const uint8_t both[6] = {0x50, 0x00, 0x4F, 0x00, 0x00, 0x00};
  ev = bleHidParseRemoteEventPure(both, sizeof(both), 0);
  assert(ev.parsed && ev.ambiguous);
  assert(ev.currentMask == (BLE_HID_KEY_BIT_LEFT | BLE_HID_KEY_BIT_RIGHT));
  assert(ev.risingMask == 0);
}

static void testOtherReportFormatsAndVoiceIgnore() {
  // 7-byte prefixed Report ID 1
  const uint8_t rep7[7] = {0x01, 0x50, 0x00, 0x00, 0x00, 0x00, 0x00};
  auto ev = bleHidParseRemoteEventPure(rep7, sizeof(rep7), 0);
  assert(ev.parsed && !ev.ambiguous);
  assert(ev.risingMask == BLE_HID_KEY_BIT_LEFT);

  const uint8_t rep7BadId[7] = {0x02, 0x50, 0x00, 0x00, 0x00, 0x00, 0x00};
  ev = bleHidParseRemoteEventPure(rep7BadId, sizeof(rep7BadId), BLE_HID_KEY_BIT_RIGHT);
  assert(!ev.parsed && ev.currentMask == BLE_HID_KEY_BIT_RIGHT && ev.risingMask == 0);

  // 8-byte standard HID Keyboard report
  const uint8_t rep8Left[8] = {0x00, 0x00, 0x50, 0x00, 0x00, 0x00, 0x00, 0x00};
  ev = bleHidParseRemoteEventPure(rep8Left, sizeof(rep8Left), 0);
  assert(ev.parsed && !ev.ambiguous);
  assert(ev.risingMask == BLE_HID_KEY_BIT_LEFT);

  const uint8_t rep8Right[8] = {0x00, 0x00, 0x00, 0x4F, 0x00, 0x00, 0x00, 0x00};
  ev = bleHidParseRemoteEventPure(rep8Right, sizeof(rep8Right), 0);
  assert(ev.parsed && !ev.ambiguous);
  assert(ev.risingMask == BLE_HID_KEY_BIT_RIGHT);

  // 2-byte Consumer Control fallback (Menu Left 0x0044, Menu Right 0x0045, Menu Pick 0x0041)
  const uint8_t consL[2] = {0x44, 0x00};
  ev = bleHidParseRemoteEventPure(consL, sizeof(consL), 0);
  assert(ev.parsed && ev.risingMask == BLE_HID_KEY_BIT_LEFT);

  const uint8_t consR[2] = {0x45, 0x00};
  ev = bleHidParseRemoteEventPure(consR, sizeof(consR), 0);
  assert(ev.parsed && ev.risingMask == BLE_HID_KEY_BIT_RIGHT);

  const uint8_t consOk[2] = {0x41, 0x00};
  ev = bleHidParseRemoteEventPure(consOk, sizeof(consOk), 0);
  assert(ev.parsed && ev.risingMask == BLE_HID_KEY_BIT_OK);

  // 120-byte vendor voice audio report must be ignored without resetting prevMask
  uint8_t voice[120] = {};
  voice[0] = 0x50;
  ev = bleHidParseRemoteEventPure(voice, sizeof(voice), BLE_HID_KEY_BIT_LEFT);
  assert(!ev.parsed && ev.currentMask == BLE_HID_KEY_BIT_LEFT && ev.risingMask == 0);

  // Short invalid lengths and null pointer
  const uint8_t one[1] = {0x50};
  ev = bleHidParseRemoteEventPure(one, sizeof(one), BLE_HID_KEY_BIT_OK);
  assert(!ev.parsed && ev.currentMask == BLE_HID_KEY_BIT_OK && ev.risingMask == 0);

  ev = bleHidParseRemoteEventPure(nullptr, 6, BLE_HID_KEY_BIT_LEFT);
  assert(!ev.parsed && ev.currentMask == BLE_HID_KEY_BIT_LEFT && ev.risingMask == 0);
}

static void testMatchersAndUtf8SafeCopy() {
  assert(bleHidNameMatchesXiaomiRemotePure("\xE5\xB0\x8F\xE7\xB1\xB3\xE8\x93\x9D\xE7\x89\x99\xE8\xAF\xAD\xE9\x9F\xB3\xE9\x81\xA5\xE6\x8E\xA7\xE5\x99\xA8"));
  assert(bleHidNameMatchesXiaomiRemotePure("MI RC"));
  assert(bleHidNameMatchesXiaomiRemotePure("XiaomiRC"));
  assert(bleHidNameMatchesXiaomiRemotePure("XMRM-002"));
  assert(bleHidNameMatchesXiaomiRemotePure("MIOM Remote"));
  assert(!bleHidNameMatchesXiaomiRemotePure("ENH_BTN"));
  assert(!bleHidNameMatchesXiaomiRemotePure(""));
  assert(!bleHidNameMatchesXiaomiRemotePure(nullptr));

  assert(bleHidAppearanceMatchesRemotePure(0x0180));
  assert(bleHidAppearanceMatchesRemotePure(0x03C0));
  assert(bleHidAppearanceMatchesRemotePure(0x03C1));
  assert(bleHidAppearanceMatchesRemotePure(0x03C4));
  assert(!bleHidAppearanceMatchesRemotePure(0x0000));

  // Full 27-byte UTF-8 name fits intact into char[36]
  const char *xiaomi = "\xE5\xB0\x8F\xE7\xB1\xB3\xE8\x93\x9D\xE7\x89\x99\xE8\xAF\xAD\xE9\x9F\xB3\xE9\x81\xA5\xE6\x8E\xA7\xE5\x99\xA8";
  char buf36[36] = {};
  bleHidCopyUtf8SafePure(buf36, sizeof(buf36), xiaomi);
  assert(std::strcmp(buf36, xiaomi) == 0);

  // Truncating inside a 3-byte UTF-8 character drops the incomplete character cleanly
  char buf5[5] = {};
  bleHidCopyUtf8SafePure(buf5, sizeof(buf5), xiaomi);
  assert(std::strlen(buf5) == 3);
  assert(std::strcmp(buf5, "\xE5\xB0\x8F") == 0);
}

static void testGestureTracker() {
  BleHidGestureTrackerPure tracker = {};
  tracker.reset();

  // 1. Zero-latency single click when neither double nor long is enabled
  tracker.setEnabledMasks(0, 0);
  auto ev = tracker.onReport(BLE_HID_KEY_BIT_LEFT, 1000, 0, false);
  assert(ev.fired && ev.keyIndex == BLE_HID_KEY_LEFT && ev.gesture == BLE_HID_GESTURE_SINGLE);
  // Release should not fire again
  ev = tracker.onReport(0, 1080, BLE_HID_KEY_BIT_LEFT, false);
  assert(!ev.fired);
  ev = tracker.tick(2000);
  assert(!ev.fired);

  // 2. Only long press enabled: single fires on release, long fires at threshold while held
  tracker.reset();
  tracker.setEnabledMasks(0, BLE_HID_KEY_BIT_OK);
  ev = tracker.onReport(BLE_HID_KEY_BIT_OK, 5000, 0, false);
  assert(!ev.fired);  // must wait to distinguish single vs long
  ev = tracker.tick(5599);
  assert(!ev.fired);
  ev = tracker.onReport(0, 5200, BLE_HID_KEY_BIT_OK, false);
  assert(ev.fired && ev.keyIndex == BLE_HID_KEY_OK && ev.gesture == BLE_HID_GESTURE_SINGLE);

  // Now hold past BLE_HID_LONG_PRESS_MS (600 ms)
  ev = tracker.onReport(BLE_HID_KEY_BIT_OK, 6000, 0, false);
  assert(!ev.fired);
  ev = tracker.tick(6599);
  assert(!ev.fired);
  ev = tracker.tick(6600);
  assert(ev.fired && ev.keyIndex == BLE_HID_KEY_OK && ev.gesture == BLE_HID_GESTURE_LONG);
  // Release after long press must not fire single
  ev = tracker.onReport(0, 6800, BLE_HID_KEY_BIT_OK, false);
  assert(!ev.fired);

  // 3. Double click enabled: single waits for gap, double fires on 2nd press
  tracker.reset();
  tracker.setEnabledMasks(BLE_HID_KEY_BIT_RIGHT, BLE_HID_KEY_BIT_RIGHT);
  ev = tracker.onReport(BLE_HID_KEY_BIT_RIGHT, 10000, 0, false);
  assert(!ev.fired);
  ev = tracker.onReport(0, 10080, BLE_HID_KEY_BIT_RIGHT, false);
  assert(!ev.fired);  // waiting for double-click window
  ev = tracker.tick(10399);
  assert(!ev.fired);
  ev = tracker.tick(10400);  // 10080 + 320
  assert(ev.fired && ev.keyIndex == BLE_HID_KEY_RIGHT && ev.gesture == BLE_HID_GESTURE_SINGLE);

  // Two presses within 320ms -> DOUBLE on 2nd press, nothing on 2nd release
  ev = tracker.onReport(BLE_HID_KEY_BIT_RIGHT, 20000, 0, false);
  assert(!ev.fired);
  ev = tracker.onReport(0, 20070, BLE_HID_KEY_BIT_RIGHT, false);
  assert(!ev.fired);
  ev = tracker.onReport(BLE_HID_KEY_BIT_RIGHT, 20200, 0, false);
  assert(ev.fired && ev.keyIndex == BLE_HID_KEY_RIGHT && ev.gesture == BLE_HID_GESTURE_DOUBLE);
  ev = tracker.onReport(0, 20280, BLE_HID_KEY_BIT_RIGHT, false);
  assert(!ev.fired);
  ev = tracker.tick(21000);
  assert(!ev.fired);

  // 4. uint32_t wrap-around safety
  tracker.reset();
  tracker.setEnabledMasks(0, BLE_HID_KEY_BIT_LEFT);
  ev = tracker.onReport(BLE_HID_KEY_BIT_LEFT, 0xFFFFFF00u, 0, false);
  assert(!ev.fired);
  ev = tracker.tick(0xFFFFFF00u + 600u);  // wraps past 0
  assert(ev.fired && ev.keyIndex == BLE_HID_KEY_LEFT && ev.gesture == BLE_HID_GESTURE_LONG);
}

static void testExtendedRemoteKeys() {
  // Keyboard Up/Down/Power/Back/Home/Menu in 6-byte report
  const uint8_t up[6] = {0x52, 0x00, 0x00, 0x00, 0x00, 0x00};
  auto ev = bleHidParseRemoteEventPure(up, sizeof(up), 0);
  assert(ev.parsed && ev.risingMask == BLE_HID_KEY_BIT_UP);

  const uint8_t down[6] = {0x51, 0x00, 0x00, 0x00, 0x00, 0x00};
  ev = bleHidParseRemoteEventPure(down, sizeof(down), 0);
  assert(ev.parsed && ev.risingMask == BLE_HID_KEY_BIT_DOWN);

  const uint8_t esc[6] = {0x29, 0x00, 0x00, 0x00, 0x00, 0x00};
  ev = bleHidParseRemoteEventPure(esc, sizeof(esc), 0);
  assert(ev.parsed && ev.risingMask == BLE_HID_KEY_BIT_BACK);

  // Consumer Control 2-byte reports: Vol+, Vol-, Home, Back, Power, Voice, Menu, TV
  const uint8_t volUp[2] = {0xE9, 0x00};
  ev = bleHidParseRemoteEventPure(volUp, sizeof(volUp), 0);
  assert(ev.parsed && ev.risingMask == BLE_HID_KEY_BIT_VOL_UP);

  const uint8_t volDn[2] = {0xEA, 0x00};
  ev = bleHidParseRemoteEventPure(volDn, sizeof(volDn), 0);
  assert(ev.parsed && ev.risingMask == BLE_HID_KEY_BIT_VOL_DOWN);

  const uint8_t home[2] = {0x23, 0x02};
  ev = bleHidParseRemoteEventPure(home, sizeof(home), 0);
  assert(ev.parsed && ev.risingMask == BLE_HID_KEY_BIT_HOME);

  const uint8_t back[2] = {0x24, 0x02};
  ev = bleHidParseRemoteEventPure(back, sizeof(back), 0);
  assert(ev.parsed && ev.risingMask == BLE_HID_KEY_BIT_BACK);

  const uint8_t power[2] = {0x30, 0x00};
  ev = bleHidParseRemoteEventPure(power, sizeof(power), 0);
  assert(ev.parsed && ev.risingMask == BLE_HID_KEY_BIT_POWER);

  const uint8_t voice[2] = {0x21, 0x02};
  ev = bleHidParseRemoteEventPure(voice, sizeof(voice), 0);
  assert(ev.parsed && ev.risingMask == BLE_HID_KEY_BIT_VOICE);

  const uint8_t menu[2] = {0x40, 0x00};
  ev = bleHidParseRemoteEventPure(menu, sizeof(menu), 0);
  assert(ev.parsed && ev.risingMask == BLE_HID_KEY_BIT_MENU);

  const uint8_t tv[2] = {0x89, 0x00};
  ev = bleHidParseRemoteEventPure(tv, sizeof(tv), 0);
  assert(ev.parsed && ev.risingMask == BLE_HID_KEY_BIT_TV);
}

int main() {
  testXiaomi6ByteReports();
  testOtherReportFormatsAndVoiceIgnore();
  testMatchersAndUtf8SafeCopy();
  testGestureTracker();
  testExtendedRemoteKeys();
  std::printf("ble_hid_remote_pure unit tests PASS\n");
  return 0;
}
