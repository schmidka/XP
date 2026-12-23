#include "sys/File.h"

#include <filesystem>
#include <fstream>
#include <span>

#include "core/XP.h"

namespace {

#if 0
void testFileReader(const std::filesystem::path& path) {
  std::cout << "Loading file: " << path << " ..." << std::endl;

  xp::sys::File file(path);
  std::cout << "  Pre-read state: " << int(file.state()) << std::endl;
  std::cout << "  Pre-read size: " << file.size() << std::endl;
  auto contents = file.read();
  std::cout << "  Post-read state: " << int(file.state()) << std::endl;
  std::cout << "  Post-read size: " << file.size() << std::endl;
  std::cout << "  Post-read data: " << std::endl;
  for (auto c : contents) {
    std::cout << c;
  }
  std::cout << std::endl;
  std::cout << "File " << path << " test done!" << std::endl << std::endl;
}
#endif

}  // namespace

namespace xp::sys {

File::File(const std::filesystem::path& path) : m_path(path), m_size(0) {
  // Check if the path exists
  if (!std::filesystem::exists(path)) {
    m_state = EState::InvalidPath;
    return;
  }

  // Check for file size. Will fail on directories, might fail on permissions.
  std::error_code ec;
  m_size = std::filesystem::file_size(path, ec);
  if (ec) {
    m_state = EState::NotAccessible;
    return;
  }

  // Seems ok, leave unloaded for now.
  m_state = EState::Unloaded;
}

bool File::readText(const std::filesystem::path& path, std::string& contents) {
  File file(path);
  auto data = file.read();
  if (file.state() != EState::Loaded) {
    return false;
  }
  contents.assign(data.data(), data.size());
  return true;
}

void File::writeTextAtomically(const std::filesystem::path& path, std::string_view contents) {
  std::error_code ec;
  auto            parent = path.parent_path();
  if (!parent.empty()) {
    std::filesystem::create_directories(parent, ec);
    if (ec) {
      XP_FATAL("could not create directory for file: %s", parent.string().c_str());
    }
  }

  auto tempPath = path;
  tempPath += ".tmp";
  {
    std::ofstream out(tempPath, std::ios::binary | std::ios::trunc);
    if (!out) {
      XP_FATAL("could not open file for writing: %s", tempPath.string().c_str());
    }
    out.write(contents.data(), std::streamsize(contents.size()));
    out.flush();
    if (!out) {
      XP_FATAL("failed writing file: %s", tempPath.string().c_str());
    }
  }

  std::filesystem::rename(tempPath, path, ec);
  if (ec) {
    XP_FATAL("could not replace file: %s", path.string().c_str());
  }
}

std::span<const char> File::read() {
  // If the file is not yet loaded, do so now.
  if (m_state == EState::Unloaded) {
    loadFile();
  }
  XP_ASSERT(m_state != EState::Unloaded);

  // Check state. Either return a view of the file contents, or nothing.
  switch (m_state) {
    case xp::sys::File::EState::Loaded:
      // Data already loaded
      return std::span<const char>(m_buffer);

    case xp::sys::File::EState::InvalidPath:
    case xp::sys::File::EState::NotAccessible:
      // No readable data.
      return std::span<const char>();
    default:
      break;
  }

  // In some ill-defined state. Should not be possible.
  XP_ASSERT(false);
  return std::span<const char>();
}

void File::loadFile() {
  // Load as binary. Note: GLSL files are UTF-8. Likely best to deal with that
  // conversion later.
  auto fileStream = std::ifstream(m_path, std::ifstream::binary);

  // If we did not get a stream, fail immediately.
  if (!fileStream) {
    m_state = EState::NotAccessible;
    return;
  }

  // Seek through the file to get the actual length. I beleive this should agree
  // with filesystem::file_size for binary streams but might as well not explode
  // in case of edits.
  fileStream.seekg(0, fileStream.end);
  m_size = fileStream.tellg();

  // Read the file into our data object.
  m_buffer.resize(m_size);
  fileStream.seekg(0, fileStream.beg);
  fileStream.read(m_buffer.data(), m_size);

  // If read failed, clear whatever we did read and mark as invalid.
  if (fileStream.fail()) {
    m_buffer.clear();
    m_state = EState::NotAccessible;
    return;
  }

  // Else read succeeded, mark accordingly.
  m_state = EState::Loaded;
}

}  // namespace xp::sys
