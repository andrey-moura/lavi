#include "lavi/spec.hpp"

#include <map>
#include <memory>
#include <string>

#include "lavi/lang/class.hpp"
#include "lavi/lang/classes.hpp"
#include "lavi/lang/function.hpp"

using namespace lavi::spec;
using api = lavi::lang::api;
using klass = lavi::lang::klass;
using source_position = lavi::lang::source_position;

static const std::string this_file = "spec/cpp/source_position_spec.cpp";

// Such as src/class.cpp:10
static std::string text(const source_position& position)
{
  return position.file_name() + ":" + std::to_string(position.line());
}

static std::string this_file_at(size_t line)
{
  return this_file + ":" + std::to_string(line);
}

static auto native_function = [](lavi::lang::interpreter*) {
  return std::shared_ptr<lavi::lang::object>();
};

#define DEFINE_WITH_MACRO(klass, name) \
  klass->define_function(#name, [](lavi::lang::interpreter*) { \
    return std::shared_ptr<lavi::lang::object>(); \
  });

// Runs Lavi code and returns the class with the name
static std::shared_ptr<klass> define_class(lavi::lang::interpreter* lavi, std::string_view name, std::string code)
{
  api::call(lavi, "eval", { api::to_object(lavi, std::move(code)) });

  return lavi->find_class(name);
}

LAVI_SPEC {
  describe("the position of a function written in C++", [] {
    it("is the first line of the call to define_function", [] {
      auto test_class = klass::create("Test");
      size_t line = __LINE__ + 1;
      test_class->define_function("sum", { "a", "b" }, [](lavi::lang::interpreter*) {
        return std::shared_ptr<lavi::lang::object>();
      });

      const auto& function = test_class->functions["sum"];

      expect(text(function->position)).to(eq(this_file_at(line)));
      expect(function->name).to(eq("sum"));
      expect(function->positional_params.size()).to(eq(2));
    });

    it("is the first line of the call to define_instance_function", [] {
      auto test_class = klass::create("Test");
      size_t line = __LINE__ + 1;
      test_class->define_instance_function("size", native_function);

      const auto& function = test_class->instance_functions["size"];

      expect(text(function->position)).to(eq(this_file_at(line)));
    });

    it("is the line which uses a macro", [] {
      auto test_class = klass::create("Test");
      size_t line = __LINE__ + 1;
      DEFINE_WITH_MACRO(test_class, name);

      const auto& function = test_class->functions["name"];

      expect(text(function->position)).to(eq(this_file_at(line)));
    });

    it("is empty when it is created by make_shared", [] {
      auto function = std::make_shared<lavi::lang::function>("name", native_function);

      expect(function->position.file_name()).to(eq(""));
      expect(function->position.line()).to(eq(0));
    });

    it("is the same in all the classes for the default functions", [] {
      auto first = klass::create("First")->functions["subclasses"];
      auto second = klass::create("Second")->functions["subclasses"];

      expect(first->position.file_name()).to(eq("src/class.cpp"));
      expect(text(first->position)).to(eq(text(second->position)));
    });

    it("is known for all the functions of the built-in classes", [] {
      std::string unknown;

      auto check = [&](const std::shared_ptr<klass>& builtin, const auto& functions) {
        for(const auto& [name, function] : functions) {
          if(!function->position.file_name().starts_with("src/") || !function->position.line()) {
            unknown += builtin->name + "." + name + " ";
          }
        }
      };

      for(const auto& builtin : lavi::lang::builtin_classes) {
        check(builtin, builtin->functions);
        check(builtin, builtin->instance_functions);
      }

      for(const auto& name : { "out", "print", "require" }) {
        if(!interpreter()->global_context->functions[name]->position.line()) {
          unknown += std::string(name) + " ";
        }
      }

      expect(unknown).to(eq(""));
    });

    it("is different for each operator and for each predicate", [] {
      auto& numbers = lavi::lang::integer_class->instance_functions;
      auto& strings = lavi::lang::string_class->instance_functions;

      expect(numbers["+"]->position.file_name()).to(eq("src/classes/add_operators.hpp"));
      expect(numbers["+"]->position.line() == numbers["-"]->position.line()).to(eq(false));
      expect(strings["alpha?"]->position.file_name()).to(eq("src/classes/string_class.cpp"));
      expect(strings["alpha?"]->position.line() == strings["digit?"]->position.line()).to(eq(false));
    });
  });

  describe("the position of a class written in C++", [] {
    it("is the line which creates it", [] {
      const auto& position = lavi::lang::array_class->position;

      expect(position.file_name()).to(eq("src/classes/array_class.cpp"));
      expect(position.line() > 0).to(eq(true));
    });
  });

  describe("the position of code written in Lavi", [] {
    it("is the line of the class and of the functions", [] {
      lavi::lang::interpreter lavi;
      std::string code = "\nclass Dog\n  fn bark\n  end\n\n  static fn create\n  end\nend";
      auto dog = define_class(&lavi, "Dog", code);

      expect(dog->position.line()).to(eq(2));
      expect(dog->position.file_name()).to(eq("eval: " + code));
      expect(dog->instance_functions["bark"]->position.line()).to(eq(3));
      expect(dog->functions["create"]->position.line()).to(eq(6));
    });

    it("is the first definition when the class is opened again", [] {
      lavi::lang::interpreter lavi;
      auto cat = define_class(&lavi, "Cat", "class Cat\nend\n\nclass Cat\n  fn meow\n  end\nend");

      expect(cat->position.line()).to(eq(1));
      expect(cat->instance_functions["meow"]->position.line()).to(eq(5));
    });

    it("is the call to define_function", [] {
      lavi::lang::interpreter lavi;
      auto bird = define_class(&lavi, "Bird", "class Bird\nend\n\nBird.define_function('sing') do\nend");

      expect(bird->instance_functions["sing"]->position.line()).to(eq(4));
    });

    it("is the item of the enum for its function", [] {
      lavi::lang::interpreter lavi;
      auto fish = define_class(&lavi, "Fish", "class Fish\n  enum Color\n    red\n    blue\n  end\nend");

      expect(fish->instance_functions["blue?"]->position.line()).to(eq(4));
    });
  });
}
