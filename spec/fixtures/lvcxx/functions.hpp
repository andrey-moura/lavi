#pragma once

#include <string>

int add(int a, int b);

// Declared and defined, so it is found twice
inline int add(int a, int b) { return a + b; }

namespace lavi {
  std::string greet(const std::string& name, bool loud = false);

  namespace process {
    int start(const std::string& path);
    bool is_running(int pid);

    class handle {
    public:
      int pid() const;
    };

    bool operator!=(const handle& a, const handle& b);
  }

  namespace {
    int hidden();
  }
}

inline int lavi::process::handle::pid() const { return 0; }
