#pragma once

#include <filesystem>
#include <string_view>

namespace xp::sys {

// OS-specific locations for application data. The implementation is
// selected at configure time: PathsWindows.cpp on Windows,
// PathsPosix.cpp elsewhere (currently stubs).
class Paths {
public:
  // Full path of the running executable. Empty if it cannot be
  // determined.
  static std::filesystem::path executablePath();

  // Per-user data directory for an application, e.g. %APPDATA%\<app>
  // on Windows. Empty if it cannot be determined.
  static std::filesystem::path userDataDirectory(std::string_view appName);

  // True if the executable lives somewhere the user can write to, as
  // opposed to a restricted install location such as Program Files.
  static bool isPortableInstall();

  // Where an application should keep session state: the executable's
  // directory for portable installs, the user data directory otherwise.
  static std::filesystem::path stateDirectory(std::string_view appName);

private:
  Paths() = delete;
};

}  // namespace xp::sys
