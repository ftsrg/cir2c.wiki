// CWE mutant of the tinyxml2 StrPair harness: CWE-476: reads through _start after Reset set it to null
#define private public
#include "tinyxml2.cpp"
using tinyxml2::StrPair;
int main() {
  StrPair p;
  p.SetStr("");
  p.Reset();
  return p._start[0];
}
