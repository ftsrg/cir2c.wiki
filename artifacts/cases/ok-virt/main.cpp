#include "shape.h"
int main() {
  Shape *sq = make_square(3);
  int a = sq->area();
  delete sq;
  return a == 9 ? 0 : 1;
}
