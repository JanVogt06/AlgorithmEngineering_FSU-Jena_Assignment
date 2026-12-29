#include "fizzbuzz.h"

// based on https://mariusbancila.ro/blog/2018/03/29/writing-cpp-unit-tests-with-catch2/
std::string fizzbuzz(int number) {
  if (number != 0) {
    const bool by_3 = number % 3 == 0;
    const bool by_5 = number % 5 == 0;
    if (by_3 && by_5) {
      return "fizzbuzz";
    }
    if (by_5) {
      return "buzz";
    }
    if (by_3) {
      return "fizz";
    }
  }
  return std::to_string(number);
}
