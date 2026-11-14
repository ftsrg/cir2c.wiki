#include "shape.h"
int main() {
  Shape *sq = make_square(3);
  int a = sq->area();
  delete sq;
  return a + sq->area() == 18 ? 0 : 1;  // use after free
}
