extern void __VERIFIER_assume(int);
struct Buf { int* data; int len; unsigned char __field2[4]; } __attribute__((packed));
void Buf__init(struct Buf* p0, int p1);
extern void* malloc(unsigned long p0);
void Buf__set(struct Buf* p0, int p1, int p2);
int Buf__get(struct Buf* p0, int p1);
void Buf__done(struct Buf* p0);
extern void free(void* p0);
int main();
void Buf__init(struct Buf* v0, int v1) {
bb2: ;
  struct Buf* this3;
  int n4;
  this3 = v0;
  n4 = v1;
  struct Buf* t5 = this3;
  int t6 = n4;
  unsigned long cast7 = (unsigned long)t6;
  unsigned long c8 = 4;
  unsigned long b9 = cast7 * c8;
  void* r10 = malloc(b9);
  int* cast11 = (int*)r10;
  t5->data = cast11;
  int t12 = n4;
  t5->len = t12;
  return;
}
void Buf__set(struct Buf* v13, int v14, int v15) {
bb16: ;
  struct Buf* this17;
  int i18;
  int v19;
  this17 = v13;
  i18 = v14;
  v19 = v15;
  struct Buf* t20 = this17;
  int t21 = v19;
  int t22 = i18;
  long cast23 = (long)t22;
  int* t24 = t20->data;
  int* ptr25 = &(t24)[cast23];
  *ptr25 = t21;
  return;
}
int Buf__get(struct Buf* v26, int v27) {
bb28: ;
  struct Buf* this29;
  int i30;
  int __retval31;
  this29 = v26;
  i30 = v27;
  struct Buf* t32 = this29;
  int t33 = i30;
  long cast34 = (long)t33;
  int* t35 = t32->data;
  int* ptr36 = &(t35)[cast34];
  int t37 = *ptr36;
  __retval31 = t37;
  int t38 = __retval31;
  return t38;
}
void Buf__done(struct Buf* v39) {
bb40: ;
  struct Buf* this41;
  this41 = v39;
  struct Buf* t42 = this41;
  int* t43 = t42->data;
  void* cast44 = (void*)t43;
  free(cast44);
  return;
}
int main() {
bb45: ;
  int __retval46;
  struct Buf b47;
  int x48;
  int c49 = 0;
  __retval46 = c49;
  int c50 = 4;
  Buf__init(&b47, c50);
  int c51 = 0;
  int c52 = 7;
  Buf__set(&b47, c51, c52);
  int c53 = 10;
  int r54 = Buf__get(&b47, c53);
  x48 = r54;
  Buf__done(&b47);
  int t55 = x48;
  __retval46 = t55;
  int t56 = __retval46;
  return t56;
}
