// test_core.cpp - tests of the app's own code, run on a PC: make -C tests test
#include "check.h"
#include "App.h"

TEST(pagesCompileOnHost) {
  CHECK(PAGE_COUNT > 0);
}

int main() {
  return runAll();
}
