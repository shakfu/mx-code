// SPDX-License-Identifier: MIT
/* deadkeys.mm -- see deadkeys.h. Manual reference counting (no ARC). */

#include "mxcode/max/platform/deadkeys.h"

#import <AppKit/AppKit.h>
#import <Carbon/Carbon.h>

namespace {

uint32_t s_dead = 0;
TISInputSourceRef s_source = nullptr; /* the layout s_dead belongs to */
std::u32string s_composed;

void observe(NSEvent *e) {
	s_composed.clear();
	if ([e type] != NSEventTypeKeyDown) { /* a click abandons the dead key */
		s_dead = 0;
		return;
	}
	TISInputSourceRef src = TISCopyCurrentKeyboardLayoutInputSource();
	if (!src || !s_source || !CFEqual(src, s_source))
		s_dead = 0;
	if (s_source)
		CFRelease(s_source);
	s_source = src;
	CFDataRef data = src ? (CFDataRef)TISGetInputSourceProperty(src, kTISPropertyUnicodeKeyLayoutData) : nullptr;
	if (data)
		s_composed = mxc::dead_key_press(CFDataGetBytePtr(data), [e keyCode], [e modifierFlags], s_dead);
}

} // namespace

std::u32string mxc::dead_key_press(const void *layout, uint16_t keycode, unsigned long mods, uint32_t &dead) {
	const bool pending = dead != 0;
	if (mods & (NSEventModifierFlagCommand | NSEventModifierFlagControl)) {
		dead = 0;
		return {};
	}
	const UInt32 carbon = (mods & NSEventModifierFlagShift ? shiftKey : 0) |
						  (mods & NSEventModifierFlagOption ? optionKey : 0) |
						  (mods & NSEventModifierFlagCapsLock ? alphaLock : 0);
	UniChar c[8];
	UniCharCount n = 0;
	UInt32 state = dead;
	const OSStatus err = UCKeyTranslate((const UCKeyboardLayout *)layout, keycode, kUCKeyActionDown,
										(carbon >> 8) & 0xFF, LMGetKbdType(), 0, &state, 8, &n, c);
	/* After composing, the high half still names the old dead key; only the low half is pending. */
	dead = err == noErr && (state & 0xFFFF) ? state : 0;
	if (err != noErr || !pending)
		return {};
	std::u32string out;
	for (UniCharCount i = 0; i < n; ++i) {
		char32_t cp = c[i];
		if (cp < 32 || cp == 127) /* Escape, Backspace, arrows: only cancel the dead key */
			return {};
		if (CFStringIsSurrogateHighCharacter(c[i]) && i + 1 < n)
			cp = CFStringGetLongCharacterForSurrogatePair(c[i], c[i + 1]), ++i;
		out += cp;
	}
	return out;
}

void mxc::watch_dead_keys() {
	static id monitor = nil;
	if (monitor)
		return;
	const NSEventMask mask = NSEventMaskKeyDown | NSEventMaskLeftMouseDown | NSEventMaskRightMouseDown;
	monitor = [[NSEvent addLocalMonitorForEventsMatchingMask:mask
													 handler:^NSEvent *(NSEvent *e) {
													   observe(e);
													   return e;
													 }] retain];
}

std::u32string mxc::take_composed() {
	std::u32string out;
	out.swap(s_composed);
	return out;
}
