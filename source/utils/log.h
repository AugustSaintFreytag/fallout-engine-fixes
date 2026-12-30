#pragma once

namespace sef::log {

	void Open(const char* logPath);

	void Write(const char* format, ...);

}

#define MLOG(...) ::sef::log::Write(__VA_ARGS__)
