// CWE mutant of the tinyxml2 StrPair harness: CWE-124: writes one before the heap buffer
#define private public
#include "tinyxml2.cpp"
using tinyxml2::StrPair;
int main() {
  StrPair p;
  p.SetStr("");
  p._start[-1] = 0;
  return 0;
}
