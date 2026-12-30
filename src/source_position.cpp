#include "lavi/lang/source_position.hpp"

#include <algorithm>
#include <string_view>

std::string lavi::lang::source_position::file_name() const
{
  if(lavi_file_name) {
    std::string path = *lavi_file_name;
#ifdef _WIN32
    std::replace(path.begin(), path.end(), '\\', '/');
#endif
    return path;
  }

  if(!native_file_name) {
    return "";
  }

  std::string path = native_file_name;
  std::string root = LAVI_PROJECT_DIR "/";
#ifdef _WIN32
  std::replace(path.begin(), path.end(), '\\', '/');
  std::replace(root.begin(), root.end(), '\\', '/');
#endif

  if(path.starts_with(root)) {
    path.erase(0, root.size());
  }

  return path;
}
