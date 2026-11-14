// CWE mutant of the tinyxml2 StrPair harness: CWE-590: Set adopts a stack array with NEEDS_DELETE, the destructor frees it
#define private public
#include "tinyxml2.cpp"
using tinyxml2::StrPair;
int main() {
  StrPair p;
  char b[2] = {0x61, 0};
  p.Set(b, b + 1, StrPair::NEEDS_DELETE);
  return 0;
}
