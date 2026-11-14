// Per-TU harness for tinyxml2.cpp: mutant: reads one past the 1 byte SetStr allocated.
#define private public
#include "tinyxml2.cpp"
int main() {
  tinyxml2::StrPair p;
  p.SetStr("");
  return p._start[1] == 0 ? 0 : 1;
}
