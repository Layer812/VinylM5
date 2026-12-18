// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
class AudioFileSource;
namespace mdxplayer {
// Existing opened AudioFileSource: MDX. May be reopened for a sibling PDX.
// Caller owns the reader; MDX/PDX bytes are read-only.
bool open(AudioFileSource& reader, const char* mdxPath);
bool next(int16_t& sample);
void close();
const char* error();
}
