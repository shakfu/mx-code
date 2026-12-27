// SPDX-License-Identifier: MIT
/* bidi.cpp -- see bidi.h. */

#include "bidi.h"

#include <SheenBidi/SheenBidi.h>

#include <algorithm>
#include <iterator>

namespace mxmd {

namespace {

SBCodepointSequence sequence(const std::string &s) { return {SBStringEncodingUTF8, (void *)s.data(), s.size()}; }

/* U+0590, the first right-to-left character, is D6 90. */
bool maybe_rtl(const std::string &s) {
	return std::any_of(s.begin(), s.end(), [](char c) { return (unsigned char)c >= 0xD6; });
}

/* The first character whose type `want` accepts. */
template <class F> bool has(const std::string &s, F want) {
	const SBCodepointSequence q = sequence(s);
	for (SBUInteger i = 0; i < s.size();)
		if (want(SBCodepointGetBidiType(SBCodepointSequenceGetCodepointAt(&q, &i))))
			return true;
	return false;
}

} // namespace

int first_direction(const std::string &text, bool rtl_only) {
	int found = -1;
	if (rtl_only && !maybe_rtl(text))
		return found;
	has(text, [&](SBBidiType t) {
		if (t == SBBidiTypeR || t == SBBidiTypeAL)
			found = 1;
		else if (t == SBBidiTypeL && !rtl_only)
			found = 0;
		return found >= 0;
	});
	return found;
}

bool bidi_levels(const std::string &text, bool rtl, std::vector<unsigned char> &levels) {
	levels.clear();
	if (text.empty() || (!rtl && !(maybe_rtl(text) && has(text, [](SBBidiType t) {
			return t == SBBidiTypeR || t == SBBidiTypeAL || t == SBBidiTypeAN || t == SBBidiTypeRLE || t == SBBidiTypeRLO ||
				   t == SBBidiTypeRLI;
		}))))
		return false;
	const SBCodepointSequence q = sequence(text);
	SBAlgorithmRef a = SBAlgorithmCreate(&q);
	if (!a)
		return false;
	while (levels.size() < text.size()) {
		SBParagraphRef p =
			SBAlgorithmCreateParagraph(a, levels.size(), text.size() - levels.size(), rtl ? 1 : 0);
		const SBUInteger n = p ? SBParagraphGetLength(p) : 0;
		if (n)
			std::copy_n(SBParagraphGetLevelsPtr(p), n, std::back_inserter(levels));
		if (p)
			SBParagraphRelease(p);
		if (!n)
			break;
	}
	SBAlgorithmRelease(a);
	if (levels.size() == text.size())
		return true;
	levels.clear();
	return false;
}

std::string bidi_display(const std::string &run) {
	if (first_direction(run, true) > 0)
		return run;
	const SBCodepointSequence q = sequence(run);
	std::string o;
	for (SBUInteger i = 0; i < run.size();) {
		const SBUInteger from = i;
		const SBCodepoint c = SBCodepointSequenceGetCodepointAt(&q, &i), m = SBCodepointGetMirror(c);
		std::string s = run.substr(from, i - from);
		if (m && m < 0x80)
			s = std::string(1, (char)m);
		else if (m && m < 0x800)
			s = {(char)(0xC0 | m >> 6), (char)(0x80 | (m & 0x3F))};
		else if (m)
			s = {(char)(0xE0 | m >> 12), (char)(0x80 | (m >> 6 & 0x3F)), (char)(0x80 | (m & 0x3F))}; /* all are below U+10000 */
		o.insert(0, s);
	}
	return o;
}

} // namespace mxmd
