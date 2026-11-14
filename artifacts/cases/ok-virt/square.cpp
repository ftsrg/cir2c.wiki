#include "shape.h"
Shape::~Shape() {}
namespace {
struct Square : Shape {
  int s;
  explicit Square(int s) : s(s) {}
  int area() const override { return s * s; }
};
}
Shape *make_square(int side) { return new Square(side); }
