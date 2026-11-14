#include "buf.h"
int main() {
  Buf b;
  b.init(4);
  b.set(0, 7);
  int x = b.get(10);        /* out-of-bounds read: len==4 */
  b.done();
  return x;
}
