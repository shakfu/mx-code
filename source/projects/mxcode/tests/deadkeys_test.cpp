// SPDX-License-Identifier: MIT
/* deadkeys_test.cpp -- dead-key composition on real macOS layouts. */

#ifdef __APPLE__

#include "test.h"

#include "mxcode/max/platform/deadkeys.h"

#include <Carbon/Carbon.h>

using namespace mxc;

namespace {

constexpr unsigned long Shift = 1 << 17, Option = 1 << 19, Command = 1 << 20; /* NSEventModifierFlags */
constexpr uint16_t KeyA = 0, KeyE = 14, KeyX = 7, KeyN = 45, KeySpace = 49, KeyDelete = 51;

struct Keyboard {
	CFArrayRef list = nullptr;
	const void *layout = nullptr;
	uint32_t dead = 0;

	explicit Keyboard(CFStringRef id) {
		const void *k = kTISPropertyInputSourceID, *v = id;
		CFDictionaryRef want = CFDictionaryCreate(nullptr, &k, &v, 1, &kCFTypeDictionaryKeyCallBacks,
												  &kCFTypeDictionaryValueCallBacks);
		list = TISCreateInputSourceList(want, true);
		CFRelease(want);
		if (!list || !CFArrayGetCount(list))
			return;
		auto src = (TISInputSourceRef)CFArrayGetValueAtIndex(list, 0);
		auto data = (CFDataRef)TISGetInputSourceProperty(src, kTISPropertyUnicodeKeyLayoutData);
		layout = data ? CFDataGetBytePtr(data) : nullptr;
	}
	~Keyboard() {
		if (list)
			CFRelease(list);
	}
	bool press(uint16_t key, unsigned long mods, const char32_t *want) {
		return layout && dead_key_press(layout, key, mods, dead) == want;
	}
};

} // namespace

TEST(deadkeys_us) {
	Keyboard kb(CFSTR("com.apple.keylayout.US"));
	CHECK(kb.press(KeyA, 0, U"")); /* no dead key: Max's own character is used */
	CHECK(kb.press(KeyN, Option, U""));
	CHECK(kb.press(KeyN, 0, U"\u00F1"));
	CHECK(kb.press(KeyN, 0, U""));
	CHECK(kb.press(KeyN, Option, U""));
	CHECK(kb.press(KeyN, Shift, U"\u00D1"));
	CHECK(kb.press(KeyN, Option, U""));
	CHECK(kb.press(KeyX, 0, U"\u02DCx")); /* do not combine: both, as macOS types them */
}

TEST(deadkeys_french) {
	Keyboard kb(CFSTR("com.apple.keylayout.French"));
	CHECK(kb.press(42, 0, U""));
	CHECK(kb.press(KeySpace, 0, U"`"));
	CHECK(kb.press(KeyN, Option, U""));
	CHECK(kb.press(KeySpace, 0, U"~"));
	CHECK(kb.press(33, 0, U""));
	CHECK(kb.press(KeyE, 0, U"\u00EA"));
}

TEST(deadkeys_cancel) {
	Keyboard kb(CFSTR("com.apple.keylayout.French"));
	CHECK(kb.press(42, 0, U""));
	CHECK(kb.press(KeyDelete, 0, U""));
	CHECK(kb.press(KeyE, 0, U""));
	CHECK(kb.press(42, 0, U""));
	CHECK(kb.press(KeyX, Command, U""));
	CHECK(kb.press(KeyE, 0, U""));
}

#endif
