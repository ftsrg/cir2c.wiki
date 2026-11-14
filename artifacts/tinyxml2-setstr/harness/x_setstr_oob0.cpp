// Cross-TU harness (its own TU, with tinyxml2.cpp): mutant: reads one past the 2 bytes SetStr allocated.
#define private public
#include "tinyxml2.h"
int main() {
  tinyxml2::StrPair p;
  p.SetStr("");
  return p._start[1] == 0 ? 0 : 1;
}
