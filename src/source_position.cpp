#include "lavi/lang/source_position.hpp"

#include <algorithm>
#include <string_view>

#include "lavi/lang/api.hpp"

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

std::shared_ptr<lavi::lang::object> lavi::lang::source_position::to_object(lavi::lang::interpreter* interpreter) const
{
  if(!m_line) {
    return lavi::lang::api::to_object(interpreter, nullptr);
  }

  lavi::lang::hash hash(interpreter);

  hash.set(lavi::lang::api::to_object(interpreter, "file"), lavi::lang::api::to_object(interpreter, file_name()));
  hash.set(lavi::lang::api::to_object(interpreter, "line"), lavi::lang::api::to_object(interpreter, m_line));

  return lavi::lang::api::to_object(interpreter, std::move(hash));
}
