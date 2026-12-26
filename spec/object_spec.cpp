#include <memory>

#include "lavi/spec.hpp"

using namespace lavi::spec;
using lavi::lang::klass;
using lavi::lang::object;

LAVI_SPEC {
  describe("object", [] {
    it("is deleted with its base when both leave the scope", [] {
      std::weak_ptr<object> weak_derived;
      std::weak_ptr<object> weak_base;

      {
        auto base_class = std::make_shared<klass>("Base");
        auto derived_class = std::make_shared<klass>("Derived");
        derived_class->base = base_class;

        auto base = std::make_shared<object>(base_class);
        auto derived = std::make_shared<object>(derived_class);
        derived->base_instance = base;

        weak_base = base;
        weak_derived = derived;

        expect(weak_base.expired()).to(eq(false));
        expect(weak_derived.expired()).to(eq(false));
      }

      expect(weak_derived.expired()).to(eq(true));
      expect(weak_base.expired()).to(eq(true));
    });
  });
}
