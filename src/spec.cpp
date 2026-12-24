// Runs the specs written in C++ with lvspec.
#include <iostream>
#include <vector>

#include <lavi/lang/lang.hpp>
#include <lavi/lang/exception.hpp>
#include <lavi/spec.hpp>

static std::shared_ptr<lavi::lang::interpreter> current_interpreter;

// A function, because the specs are added before main
static std::vector<void (*)()>& blocks()
{
  static std::vector<void (*)()> list;
  return list;
}

// Calls a function of lvspec with a C++ block
static void call_with_block(
  std::string_view name,
  std::string what,
  std::function<void()> block
)
{
  auto* interpreter = lavi::spec::interpreter();

  lavi::lang::api::call(
    interpreter,
    name,
    nullptr,
    { lavi::lang::api::to_object(interpreter, std::move(what)) },
    {},
    [&block](lavi::lang::interpreter* interpreter) {
      try {
        block();
      } catch(const lavi::lang::exception&) {
        throw;
      } catch(const std::exception& e) {
        // Lavi can only catch its own exceptions
        throw lavi::lang::exception(interpreter, e.what());
      }

      return std::shared_ptr<lavi::lang::object>();
    }
  );
}

lavi::lang::interpreter* lavi::spec::interpreter()
{
  return current_interpreter.get();
}

void lavi::spec::describe(std::string what, std::function<void()> block)
{
  call_with_block("describe", std::move(what), std::move(block));
}

void lavi::spec::context(std::string what, std::function<void()> block)
{
  call_with_block("context", std::move(what), std::move(block));
}

void lavi::spec::it(std::string what, std::function<void()> block)
{
  call_with_block("it", std::move(what), std::move(block));
}

void lavi::spec::fail(const std::string& message)
{
  throw lavi::lang::exception(
    interpreter(),
    message,
    interpreter()->find_class("ExpectationNotMetError")
  );
}

lavi::spec::registration::registration(void (*block)())
{
  blocks().push_back(block);
}

int main(int argc, char** argv)
{
  try {
    current_interpreter = std::make_shared<lavi::lang::interpreter>();

    // Called by cpp.lv, after it loads lvspec
    current_interpreter->global_context->functions["run_cpp_specs"] =
      std::make_shared<lavi::lang::function>(
        "run_cpp_specs",
        [](lavi::lang::interpreter*) {
          for(auto block : blocks()) {
            block();
          }

          return std::shared_ptr<lavi::lang::object>();
        }
      );

    std::filesystem::path lvspec = LAVI_PROJECT_DIR "/utility/lvspec";

    auto failed_tests = lavi::lang::api::evaluate(
      current_interpreter.get(),
      lvspec / "src" / "cpp.lv",
      argc,
      argv
    );

    return failed_tests->as<lavi::lang::int_t>() ? 1 : 0;
  } catch(const std::exception& e) {
    std::cerr << e.what() << std::endl;
    return 1;
  }
}
