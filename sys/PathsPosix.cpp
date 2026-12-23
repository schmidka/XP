#include "sys/Paths.h"

// Stubs: XP has not been built or used on POSIX systems yet. These
// report that no location is known rather than guessing one.

namespace xp::sys {

std::filesystem::path Paths::executablePath() { return {}; }

std::filesystem::path Paths::userDataDirectory(std::string_view) { return {}; }

bool Paths::isPortableInstall() { return false; }

std::filesystem::path Paths::stateDirectory(std::string_view) { return {}; }

}  // namespace xp::sys
