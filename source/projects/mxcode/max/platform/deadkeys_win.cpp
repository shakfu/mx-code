// SPDX-License-Identifier: MIT
/* deadkeys_win.cpp -- see deadkeys.h. Not checked whether Max on Windows needs this. */

#include "mxcode/max/platform/deadkeys.h"

void mxc::watch_dead_keys() {}

std::u32string mxc::take_composed() { return {}; }
