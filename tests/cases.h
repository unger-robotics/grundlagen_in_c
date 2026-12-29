// ju -- 29-Dez-26 -- cases.h
/* Gemeinsamer Testablauf für C und C++. Ein fehlender Treffer ist ein Aufruffehler. */
#ifndef GRUNDLAGEN_CASES_H
#define GRUNDLAGEN_CASES_H
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

typedef struct {
  const char *id;
  const char *description;
  bool (*check)(void);
} TestCase;

// Auch bei Builds mit NDEBUG müssen die Prüfungen ausgeführt werden.
#define CHECK(expression)                                                                          \
  do {                                                                                             \
    if (!(expression)) {                                                                           \
      fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #expression);                             \
      return false;                                                                                \
    }                                                                                              \
  } while (0)

static int run_cases(int argc, char **argv, const TestCase *cases, size_t count) {
  if (argc > 2) {
    fprintf(stderr, "Aufruf: %s [Fall-ID]\n", argv[0]);
    return 2;
  }
  size_t selected = 0, passed = 0;
  for (size_t i = 0; i < count; ++i) {
    if (argc == 2 && strcmp(argv[1], cases[i].id) != 0)
      continue;
    const bool ok = cases[i].check();
    printf("%s  %-7s %s\n", cases[i].id, ok ? "OK" : "FEHLER", cases[i].description);
    ++selected;
    if (ok)
      ++passed;
  }
  if (selected == 0) {
    fprintf(stderr, "Unbekannter Testfall: %s\n", argv[1]);
    return 2;
  }
  printf("%zu von %zu Tests bestanden.\n", passed, selected);
  return passed != selected;
}

#endif
