#include "utils/log.h"

#include <Windows.h>

#include <cstdarg>
#include <cstdio>
#include <mutex>

namespace sef::log {

	namespace {

		std::mutex g_lock;
		std::FILE* g_file = nullptr;
		ULONGLONG g_startTime = 0;

	}

	// Opens log file at path, overwriting previous log file.
	void Open(const char* logPath) {
		std::lock_guard guard(g_lock);

		if (g_file) {
			return;
		}

		// Share mode allows other processes to read log file while game runs.
		g_file = _fsopen(logPath, "w", _SH_DENYWR);
		g_startTime = GetTickCount64();
	}

	// Writes one formatted line to log file.
	//
	// Thread: Any
	void Write(const char* format, ...) {
		// Longer lines are truncated.
		char line[1024];

		va_list arguments;
		va_start(arguments, format);
		std::vsnprintf(line, sizeof(line), format, arguments);
		va_end(arguments);

		std::lock_guard guard(g_lock);

		if (!g_file) {
			return;
		}

		std::fprintf(g_file, "%8llu [%05lu] %s\n", GetTickCount64() - g_startTime, GetCurrentThreadId(), line);
		std::fflush(g_file);
	}

}
