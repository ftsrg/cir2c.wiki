// CWE mutant of the tinyxml2 StrPair harness: CWE-761: advances _start, the destructor frees an interior pointer
#define private public
#include "tinyxml2.cpp"
using tinyxml2::StrPair;
int main() {
  StrPair p;
  p.SetStr("a");
  p._start++;
  return 0;
}
