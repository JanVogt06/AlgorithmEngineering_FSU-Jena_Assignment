#include "catch.hpp"
#include "fizzbuzz.h"

// test cases based on
// https://mariusbancila.ro/blog/2018/03/29/writing-cpp-unit-tests-with-catch2/

TEST_CASE("zero", "[classic]") {
  REQUIRE(fizzbuzz(0) == "0");
}

TEST_CASE("positive numbers", "[classic]") {
  SECTION("all numbers up to 10") {
    REQUIRE(fizzbuzz(1) == "1");
    REQUIRE(fizzbuzz(2) == "2");
    REQUIRE(fizzbuzz(3) == "fizz");
    REQUIRE(fizzbuzz(4) == "4");
    REQUIRE(fizzbuzz(5) == "buzz");
    REQUIRE(fizzbuzz(6) == "fizz");
    REQUIRE(fizzbuzz(7) == "7");
    REQUIRE(fizzbuzz(8) == "8");
    REQUIRE(fizzbuzz(9) == "fizz");
    REQUIRE(fizzbuzz(10) == "buzz");
  }

  SECTION("multiples of only 3 up to 100") {
    for (int i = 3; i <= 100; i += 3) {
      if (i % 5 != 0) {
        REQUIRE(fizzbuzz(i) == "fizz");
      }
    }
  }

  SECTION("multiples of only 5 up to 100") {
    for (int i = 5; i <= 100; i += 5) {
      if (i % 3 != 0) {
        REQUIRE(fizzbuzz(i) == "buzz");
      }
    }
  }

  SECTION("multiples of 3 and 5 up to 100") {
    for (int i = 15; i <= 100; i += 15) {
      REQUIRE(fizzbuzz(i) == "fizzbuzz");
    }
  }
}

TEST_CASE("negative numbers", "[classic]") {
  REQUIRE(fizzbuzz(-1) == "-1");
  REQUIRE(fizzbuzz(-2) == "-2");
  REQUIRE(fizzbuzz(-3) == "fizz");
  REQUIRE(fizzbuzz(-4) == "-4");
  REQUIRE(fizzbuzz(-5) == "buzz");
  REQUIRE(fizzbuzz(-6) == "fizz");
  REQUIRE(fizzbuzz(-7) == "-7");
  REQUIRE(fizzbuzz(-8) == "-8");
  REQUIRE(fizzbuzz(-9) == "fizz");
  REQUIRE(fizzbuzz(-10) == "buzz");
}
