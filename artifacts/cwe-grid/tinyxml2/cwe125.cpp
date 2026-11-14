// CWE mutant of the tinyxml2 StrPair harness: CWE-125: reads one past the 1-byte heap buffer
#define private public
#include "tinyxml2.cpp"
using tinyxml2::StrPair;
int main() {
  StrPair p;
  p.SetStr("");
  return p._start[1] == 0 ? 0 : 1;
}
