#include "lavi/spec.hpp"

using namespace lavi::spec;
using api = lavi::lang::api;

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

  describe("api::declare", [] {
    it("declares a variable with a C++ value", [] {
      lavi::lang::interpreter lavi;
      api::declare(&lavi, "price", 80);

      auto result = api::call(&lavi, "eval", { api::to_object(&lavi, "price + 1") });

      expect(result->as<lavi::lang::int_t>()).to(eq(81));
    });

    it("declares a variable with an existing object", [] {
      lavi::lang::interpreter lavi;
      auto object = api::to_object(&lavi, "Lavi");
      api::declare(&lavi, "language", object);

      auto result = api::call(&lavi, "eval", { api::to_object(&lavi, "language") });

      expect(result->as<std::string>()).to(eq("Lavi"));
    });

    it("declares a null variable", [] {
      lavi::lang::interpreter lavi;
      std::shared_ptr<lavi::lang::object> no_object;
      api::declare(&lavi, "from_value", nullptr);
      api::declare(&lavi, "from_object", no_object);

      auto from_value = api::call(&lavi, "eval", { api::to_object(&lavi, "from_value") });
      auto from_object = api::call(&lavi, "eval", { api::to_object(&lavi, "from_object") });

      expect(from_value->klass == lavi::lang::null_class).to(eq(true));
      expect(from_object->klass == lavi::lang::null_class).to(eq(true));
    });

    it("replaces a variable which already exists", [] {
      lavi::lang::interpreter lavi;
      api::declare(&lavi, "price", 80);
      api::declare(&lavi, "price", "free");

      auto result = api::call(&lavi, "eval", { api::to_object(&lavi, "price") });

      expect(result->as<std::string>()).to(eq("free"));
    });

    it("declares a global variable when no function is being executed", [] {
      lavi::lang::interpreter lavi;
      api::declare(&lavi, "price", 80);

      expect(lavi.global_context->variables.contains("price")).to(eq(true));
    });

    it("declares a local variable inside a function", [] {
      lavi::lang::interpreter lavi;
      api::declare(&lavi, "price", 80);

      lavi.push_context();
      api::declare(&lavi, "price", 50);
      auto local = lavi.current_context->variables["price"];
      lavi.pop_context();

      auto global = api::call(&lavi, "eval", { api::to_object(&lavi, "price") });

      expect(local->as<lavi::lang::int_t>()).to(eq(50));
      expect(global->as<lavi::lang::int_t>()).to(eq(80));
    });
  });

  describe("an instance of api", [] {
    it("creates its own interpreter", [] {
      api lavi;
      lavi.evaluate(LAVI_PROJECT_DIR "/spec/fixtures/api/greet.lv");

      auto greeting = lavi.call("greet", { lavi.to_object("C++") });

      expect(lavi.cast<std::string>(greeting)).to(eq("Hello, C++!"));
    });

    it("uses the given interpreter", [] {
      lavi::lang::interpreter interpreter;
      api lavi(&interpreter);

      expect(lavi.interpreter() == &interpreter).to(eq(true));

      lavi.call("eval", { lavi.to_object("fn from_instance\n  7\nend") });
      auto result = api::call(&interpreter, "from_instance");

      expect(result->as<lavi::lang::int_t>()).to(eq(7));
    });

    it("keeps its interpreter alive in the copies", [] {
      auto original = std::make_unique<api>();
      api copy = *original;
      original.reset();

      auto result = copy.call("eval", { copy.to_object("1 + 1") });

      expect(result->as<lavi::lang::int_t>()).to(eq(2));
    });

    it("declares variables", [] {
      api lavi;
      lavi.declare("price", 80);
      lavi.declare("discount", lavi.to_object(10));

      auto result = lavi.call("eval", { lavi.to_object("price - discount") });

      expect(result->as<lavi::lang::int_t>()).to(eq(70));
    });

    it("has the other methods of the static API", [] {
      api lavi;
      auto text = lavi.new_object(lavi::lang::string_class);
      auto number = lavi.to_object(1);

      expect(lavi.is_a(text, lavi::lang::string_class)).to(eq(true));
      expect(lavi.is_a(number, lavi::lang::string_class)).to(eq(false));
      expect(lavi.responds_to(number, "to_string")).to(eq(true));
      expect(lavi.is_truthy(lavi.to_object(nullptr))).to(eq(false));
      expect(lavi.cast<std::string>(lavi.call("to_string", number))).to(eq("1"));
      expect(lavi.load("api_spec_load", "1 + 1").childrens().empty()).to(eq(false));

      lavi.call("eval", { lavi.to_object("fn api_yield\n  yield\nend") });
      auto yielded = lavi.call("api_yield", nullptr, {}, {}, [](auto* interpreter) {
        return api(interpreter).to_object(3);
      });

      expect(yielded->template as<lavi::lang::int_t>()).to(eq(3));
    });

    it("yields to the block of the current function", [] {
      api lavi;
      lavi.interpreter()->push_context();
      lavi.interpreter()->current_context->given_native_block = [](auto* interpreter) {
        return interpreter->current_context->positional_params[0];
      };

      auto result = lavi.yield({ lavi.to_object(5) });
      lavi.interpreter()->pop_context();

      expect(result->as<lavi::lang::int_t>()).to(eq(5));
    });
  });
}
