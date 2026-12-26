#include <memory>

#include "lavi/lang/api.hpp"
#include "lavi/lang/extension.hpp"

class fixture_extension : public lavi::lang::extension
{
public:
  fixture_extension() : lavi::lang::extension("fixture")
  {
  }
};

LAVI_EXTENSION(fixture_extension)
