// CWE mutant of the tinyxml2 StrPair harness: CWE-122/787: writes one past the 1-byte heap buffer
#define private public
#include "tinyxml2.cpp"
using tinyxml2::StrPair;
int main() {
  StrPair p;
  p.SetStr("");
  p._start[1] = 0x78;
  return 0;
}
