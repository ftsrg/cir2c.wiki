// CWE mutant of the tinyxml2 StrPair harness: CWE-401: drops the only pointer to the buffer
#define private public
#include "tinyxml2.cpp"
using tinyxml2::StrPair;
int main() {
  StrPair p;
  p.SetStr("");
  p._start = 0;
  return 0;
}
