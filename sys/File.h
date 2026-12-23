#pragma once

#include <cstddef>
#include <filesystem>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace xp::sys {

//////////
// File
//
// File abstraction that lazily loads a file when requested via a call to read.
// Aimed at reading shaders right now. Will see how this works out once
// textures are a thing. The instance interface is read-only and not
// thread-safe; one-shot text reads and atomic writes are provided as
// statics for callers that do not need lazy loading.
class File {
public:
  // Possible states of a file
  //   InvalidPath: the path specified does not exist, far as we can tell.
  //   NotAccessible: there is a file here, but we cannot read the contents.
  //   Unloaded: there is a file, but we haven't read it yet.
  //   Loaded: there is a file here, it has been read into a buffer.
  enum class EState {
    InvalidPath   = -1,
    NotAccessible = -2,
    Unloaded      = 1,
    Loaded        = 2
  };

  File(const std::filesystem::path& path);
  virtual ~File() = default;

  // Read the whole file into a string. Returns false if the file is
  // missing, unreadable, or fails mid-read; an empty file succeeds
  // with an empty string.
  static bool readText(const std::filesystem::path& path, std::string& contents);

  // Write contents to a temporary file next to `path`, then rename it
  // over `path`, creating parent directories as needed. Aborts on
  // failure, leaving any previous file at `path` untouched.
  static void writeTextAtomically(const std::filesystem::path& path, std::string_view contents);

  // Get the file data. The first call to this function will load the file
  // into memory
  std::span<const char> read();

  EState state() { return m_state; }

  // File size in bytes.
  // After construction this is the size as returned by the filesystem. After
  // reading this is the actual size in memory. These values should be the same
  // on all relevant OSs if the read succeeds and the file isn't changed.
  size_t size() { return m_size; }

private:
  std::filesystem::path m_path;
  size_t                m_size;
  std::vector<char>     m_buffer;
  EState                m_state;

  // Copy file contents to m_buffer
  void loadFile();

  // Disallow copying since we might have giant evil buffers.
  File(const File& other)            = delete;
  File& operator=(const File& other) = delete;
};

}  // namespace xp::sys
