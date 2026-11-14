// Cross-TU harness (its own TU, with tinyxml2.cpp): SetStr allocates and copies, the destructor's Reset frees.
#define private public
#include "tinyxml2.h"
int main() {
  tinyxml2::StrPair p;
  p.SetStr("");
  return p._start[0] == 0 ? 0 : 1;
}
