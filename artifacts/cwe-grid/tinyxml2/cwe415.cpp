// CWE mutant of the tinyxml2 StrPair harness: CWE-415: frees the buffer, then the destructor frees it again
#define private public
#include "tinyxml2.cpp"
using tinyxml2::StrPair;
int main() {
  StrPair p;
  p.SetStr("");
  delete[] p._start;
  return 0;
}
