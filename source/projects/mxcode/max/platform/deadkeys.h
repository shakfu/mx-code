// SPDX-License-Identifier: MIT
/* deadkeys.h -- characters typed with a dead key, such as ~ then n. Main thread.
 * Max calls a box's key method only for the second key, and with its plain character.
 * deadkeys.mm (macOS), deadkeys_win.cpp (Windows: no-op). */

#pragma once

#include <cstdint>
#include <string>

namespace mxc {

/* Starts observing key presses; later calls do nothing. Events pass through unchanged. */
void watch_dead_keys();

/* What the current key press makes with the dead key before it; "" if there was none.
 * One character (n with a tilde) or, where the two do not combine, both ("~x"). */
std::u32string take_composed();

#ifdef __APPLE__
/* One key press. `layout` is a UCKeyboardLayout, `mods` are NSEventModifierFlags,
 * `dead` is the state carried between presses, 0 at the start. */
std::u32string dead_key_press(const void *layout, uint16_t keycode, unsigned long mods, uint32_t &dead);
#endif

} // namespace mxc
