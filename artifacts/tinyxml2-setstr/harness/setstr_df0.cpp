// Per-TU harness for tinyxml2.cpp: mutant: frees the buffer, so the destructor frees it again.
#define private public
#include "tinyxml2.cpp"
int main() {
  tinyxml2::StrPair p;
  p.SetStr("");
  delete[] p._start;
  return 0;
}
