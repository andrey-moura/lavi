#include "lavi/spec.hpp"

using namespace lavi::spec;
namespace api = lavi::lang::api;

LAVI_SPEC {
  describe("api::call", [] {
    it("calls a function after evaluate returns", [] {
      lavi::lang::interpreter lavi;
      api::evaluate(&lavi, LAVI_PROJECT_DIR "/spec/fixtures/api/greet.lv");

      auto name = api::to_object(&lavi, "C++");
      auto greeting = api::call(&lavi, "greet", { name });

      expect(greeting->as<std::string>()).to(eq("Hello, C++!"));
    });

    it("calls a function when nothing was evaluated", [] {
      lavi::lang::interpreter lavi;

      auto code = api::to_object(&lavi, "1 + 1");
      auto result = api::call(&lavi, "eval", { code });

      expect(result->as<lavi::lang::int_t>()).to(eq(2));
    });
  });
}
