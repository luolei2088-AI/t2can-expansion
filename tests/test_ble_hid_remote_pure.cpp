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

int main() {
  testXiaomi6ByteReports();
  testOtherReportFormatsAndVoiceIgnore();
  testMatchersAndUtf8SafeCopy();
  std::printf("ble_hid_remote_pure unit tests PASS\n");
  return 0;
}
