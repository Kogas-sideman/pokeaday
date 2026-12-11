/*
  check.h - a very small test kit for the tests that run on a PC.

    TEST(somethingWorks) {
      CHECK(1 + 1 == 2);
      CHECK_EQ(answer(), 42);
      CHECK_STR(name(), "Pikachu");
    }

  runAll() runs every TEST and says how many passed.
*/
#pragma once
#include <stdio.h>
#include <string.h>

struct TestCase {
  const char* name;
  void (*run)();
  TestCase* next;
};

inline TestCase*& firstTest() {
  static TestCase* first = nullptr;
  return first;
}
inline int& failures() {                  // in the test that's running
  static int count = 0;
  return count;
}

struct AddTest {
  TestCase test;
  AddTest(const char* name, void (*run)()) : test{ name, run, nullptr } {
    TestCase** last = &firstTest();       // keep them in the order they're written
    while (*last) last = &(*last)->next;
    *last = &test;
  }
};

#define TEST(name)                                  \
  static void name();                               \
  static AddTest add_##name(#name, name);           \
  static void name()

#define CHECK(cond)                                                                 \
  do {                                                                              \
    if (!(cond)) {                                                                  \
      printf("    %s:%d: CHECK(%s) failed\n", __FILE__, __LINE__, #cond);           \
      failures()++;                                                                 \
    }                                                                               \
  } while (0)

#define CHECK_EQ(a, b)                                                              \
  do {                                                                              \
    long long checkA = (long long)(a), checkB = (long long)(b);                     \
    if (checkA != checkB) {                                                         \
      printf("    %s:%d: %s is %lld, wanted %lld\n", __FILE__, __LINE__, #a, checkA, checkB); \
      failures()++;                                                                 \
    }                                                                               \
  } while (0)

#define CHECK_STR(a, b)                                                             \
  do {                                                                              \
    const char* checkA = (a);                                                       \
    const char* checkB = (b);                                                       \
    if (!checkA || strcmp(checkA, checkB) != 0) {                                   \
      printf("    %s:%d: %s is \"%s\", wanted \"%s\"\n", __FILE__, __LINE__, #a,     \
             checkA ? checkA : "(null)", checkB);                                   \
      failures()++;                                                                 \
    }                                                                               \
  } while (0)

inline int runAll() {
  int passed = 0, failed = 0;
  for (TestCase* t = firstTest(); t; t = t->next) {
    failures() = 0;
    t->run();
    if (failures()) {
      printf("FAIL  %s\n", t->name);
      failed++;
    } else {
      passed++;
    }
  }
  printf("%d passed, %d failed\n", passed, failed);
  return failed ? 1 : 0;
}
