// CWE mutant of the tinyxml2 StrPair harness: CWE-121/126: SetStr on an unterminated stack array, strlen reads past it
#define private public
#include "tinyxml2.cpp"
using tinyxml2::StrPair;
int main() {
  StrPair p;
  char b[1] = {0x61};
  p.SetStr(b);
  return 0;
}
