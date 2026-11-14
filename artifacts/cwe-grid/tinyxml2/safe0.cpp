// CWE mutant of the tinyxml2 StrPair harness: control: no bug
#define private public
#include "tinyxml2.cpp"
using tinyxml2::StrPair;
int main() {
  StrPair p;
  p.SetStr("");
  return p._start[0] == 0 ? 0 : 1;
}
