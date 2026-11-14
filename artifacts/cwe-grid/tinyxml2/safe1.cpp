// CWE mutant of the tinyxml2 StrPair harness: control: Set adopts a heap buffer, the destructor frees it
#define private public
#include "tinyxml2.cpp"
using tinyxml2::StrPair;
int main() {
  StrPair p;
  char *b = new char[2]; b[0] = 0;
  p.Set(b, b + 1, StrPair::NEEDS_DELETE);
  return p._start[0];
}
