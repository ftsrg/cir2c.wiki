#pragma once
struct Shape {
  virtual ~Shape();
  virtual int area() const = 0;
};
Shape *make_square(int side);
