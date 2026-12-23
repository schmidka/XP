#include "sys/Paths.h"

#include <cwctype>
#include <vector>

#include <windows.h>

namespace xp::sys {
namespace {

// True if `path` is `root` itself or lies below it, comparing
// case-insensitively as Windows paths require.
bool isBelow(const std::filesystem::path& path, const std::filesystem::path& root) {
  if (root.empty()) {
    return false;
  }
  std::wstring child = path.wstring();
  std::wstring base  = root.wstring();
  if (child.size() < base.size()) {
    return false;
  }
  for (size_t i = 0; i < base.size(); ++i) {
    if (std::towupper(child[i]) != std::towupper(base[i])) {
      return false;
    }
  }
  // The match must end on a path boundary, so C:\Program Files2 does
  // not count as being inside C:\Program Files.
  return child.size() == base.size() || child[base.size()] == L'\\' || child[base.size()] == L'/';
}

std::filesystem::path envDirectory(const char* name) {
  char* value = nullptr;
  size_t length = 0;
  if (_dupenv_s(&value, &length, name) != 0 || value == nullptr) {
    return {};
  }
  std::filesystem::path result(value);
  std::free(value);
  return result;
}

}  // namespace

std::filesystem::path Paths::executablePath() {
  std::vector<wchar_t> buffer(1024);
  for (;;) {
    DWORD written = GetModuleFileNameW(nullptr, buffer.data(), DWORD(buffer.size()));
    if (written == 0) {
      return {};
    }
    if (written < buffer.size()) {
      return std::filesystem::path(buffer.data());
    }
    buffer.resize(buffer.size() * 2);
  }
}

std::filesystem::path Paths::userDataDirectory(std::string_view appName) {
  std::filesystem::path appData = envDirectory("APPDATA");
  if (appData.empty()) {
    return {};
  }
  return appData / std::filesystem::path(appName);
}

bool Paths::isPortableInstall() {
  std::filesystem::path dir = executablePath().parent_path();
  if (dir.empty()) {
    return false;
  }
  return !isBelow(dir, envDirectory("ProgramFiles")) && !isBelow(dir, envDirectory("ProgramFiles(x86)")) &&
         !isBelow(dir, envDirectory("SystemRoot"));
}

std::filesystem::path Paths::stateDirectory(std::string_view appName) {
  if (isPortableInstall()) {
    return executablePath().parent_path();
  }
  return userDataDirectory(appName);
}

}  // namespace xp::sys
