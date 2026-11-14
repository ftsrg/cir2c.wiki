// Per-TU harness for tinyxml2.cpp: mutant: drops the only pointer to the buffer, so it leaks.
#define private public
#include "tinyxml2.cpp"
int main() {
  tinyxml2::StrPair p;
  p.SetStr("");
  p._start = 0;
  return 0;
}
