// CWE mutant of the tinyxml2 StrPair harness: CWE-416: reads the buffer after Reset freed it
#define private public
#include "tinyxml2.cpp"
using tinyxml2::StrPair;
int main() {
  StrPair p;
  p.SetStr("");
  char *s = p._start;
  p.Reset();
  return s[0];
}
