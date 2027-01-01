#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace sef::engine {

	std::vector<std::string> GetFilesMatchingPattern(const char* searchPattern, const char* basePath, std::uint32_t archiveType);

}
