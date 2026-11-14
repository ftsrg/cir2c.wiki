#ifndef BUF_H
#define BUF_H
class Buf {
  int* data;
  int len;
public:
  void init(int n);
  void set(int i, int v);
  int get(int i);
  void done();
};
#endif
