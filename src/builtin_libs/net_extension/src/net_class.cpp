#include "lavi/lang/api.hpp"

std::shared_ptr<lavi::lang::klass> net_class = nullptr;

void create_net_class()
{
  /// @brief The namespace of the network classes. It needs import :net.
  net_class = lavi::lang::klass::create_builtin("Net");
}