#include "lavi/spec.hpp"

using namespace lavi::spec;
namespace api = lavi::lang::api;

using object = std::shared_ptr<lavi::lang::object>;

// Runs Lavi code, such as a function declaration
static object eval(std::string code)
{
  return api::call(
    interpreter(),
    "eval",
    nullptr,
    { api::to_object(interpreter(), std::move(code)) }
  );
}

static object call(std::string_view name, lavi::lang::native_block block)
{
  return api::call(interpreter(), name, nullptr, {}, {}, std::move(block));
}

LAVI_SPEC {
  describe("a C++ block", [] {
    it("is run by yield", [] {
      eval("fn native_yield\n  yield\nend");

      auto result = call("native_yield", [](auto* interpreter) {
        return api::to_object(interpreter, 42);
      });

      expect(result->as<lavi::lang::int_t>()).to(eq(42));
    });

    it("receives the parameters of yield", [] {
      eval("fn native_yield_params\n  yield(1, 2)\nend");

      auto result = call("native_yield_params", [](auto* interpreter) {
        auto& params = interpreter->current_context->positional_params;
        int sum = params[0]->template as<lavi::lang::int_t>() +
          params[1]->template as<lavi::lang::int_t>();

        return api::to_object(interpreter, sum);
      });

      expect(result->as<lavi::lang::int_t>()).to(eq(3));
    });

    it("is run by yield inside try", [] {
      eval("fn native_try\n  try\n    yield\n  catch(e)\n  end\nend");

      int count = 0;

      call("native_try", [&](auto*) {
        count++;
        return object();
      });

      expect(count).to(eq(1));
    });

    it("is run by a native function", [] {
      int sum = 0;
      auto array = eval("[1, 2, 3]");

      api::call(interpreter(), "each", array, {}, {}, [&](auto* interpreter) {
        auto& params = interpreter->current_context->positional_params;
        sum += params[0]->template as<lavi::lang::int_t>();
        return object();
      });

      expect(sum).to(eq(6));
    });

    it("is seen by block_given?", [] {
      eval("fn native_block_given\n  block_given?\nend");

      auto with_block = call("native_block_given", [](auto*) {
        return object();
      });
      auto without_block = call("native_block_given", nullptr);

      expect(api::is_truthy(interpreter(), with_block)).to(eq(true));
      expect(api::is_truthy(interpreter(), without_block)).to(eq(false));
    });

    it("is run by a function created with define_function", [] {
      eval(
        "class NativeDefined\nend\n"
        "fn native_define\n"
        "  NativeDefined.define_function('run') do\n    yield\n  end\n"
        "end\n"
        "native_define do\n  1\nend"
      );

      auto defined = eval("NativeDefined.new");
      auto result = api::call(
        interpreter(), "run", defined, {}, {}, [](auto* interpreter) {
          return api::to_object(interpreter, 2);
        }
      );

      expect(result->as<lavi::lang::int_t>()).to(eq(2));
    });

    it("is run by instance_eval with the object as self", [] {
      eval("fn native_instance_eval\n  'object'.instance_eval\nend");

      auto result = call("native_instance_eval", [](auto* interpreter) {
        return interpreter->current_context->self->shared_from_this();
      });

      expect(result->as<std::string>()).to(eq("object"));
    });
  });
}
