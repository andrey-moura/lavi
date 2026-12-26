#include <stdexcept>

#include "lavi/lang/exception.hpp"
#include "lavi/spec.hpp"

using namespace lavi::spec;

enum class color { red, green };

struct point
{
  int x;
  bool operator==(const point&) const = default;
};

// The message of the failure, or an empty string
static std::string failure(std::function<void()> block)
{
  try {
    block();
  } catch(const lavi::lang::exception& e) {
    return std::string(e.exception_object->klass->name) + ": " + e.what();
  }

  return "";
}

LAVI_SPEC {
  describe("expect", [] {
    it("accepts equal values", [] {
      expect(1).to(eq(1));
      expect(std::string("a")).to(eq("a"));
    });

    it("accepts types which Lavi does not know", [] {
      expect(color::red).to(eq(color::red));
      expect(color::red).to_not(eq(color::green));
      expect(point { 1 }).to(eq(point { 1 }));
      expect(point { 1 }).to_not(eq(point { 2 }));
    });

    it("throws ExpectationNotMetError with different values", [] {
      auto message = failure([] { expect(1).to(eq(2)); });

      expect(message).to(
        eq("ExpectationNotMetError: Expected 2, but got 1")
      );
    });

    it("throws ExpectationNotMetError with to_not", [] {
      auto message = failure([] { expect(1).to_not(eq(1)); });

      expect(message).to(
        eq("ExpectationNotMetError: Expected a value different from 1")
      );
    });
  });
}
