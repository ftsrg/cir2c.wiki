extern void __VERIFIER_assume(int);
extern void abort(void);
struct Shape { void* __field0; };
struct _anonymous_namespace___Square { struct Shape __field0; int s; unsigned char __field2[4]; } __attribute__((packed));
struct anon_struct_0 { unsigned char* __field0[5]; };
struct anon_struct_1 { unsigned char* __field0; unsigned char* __field1; };
struct anon_struct_2 { unsigned char* __field0; unsigned char* __field1; unsigned char* __field2; };
int __VERIFIER_virtual_call_int(void* __obj, int __slot) {
  void* __fn = ((void**)*(void**)__obj)[__slot];
  int (*__g)(void*) = (int(*)(void*))__fn;
  return __g(__obj);
}
void __VERIFIER_virtual_call_void(void* __obj, int __slot) {
  void* __fn = ((void**)*(void**)__obj)[__slot];
  void (*__g)(void*) = (void(*)(void*))__fn;
  __g(__obj);
}
extern void *_ZTVN10__cxxabiv117__class_type_infoE[];
extern void *_ZTVN10__cxxabiv120__si_class_type_infoE[];
extern unsigned char _ZTI5Shape[];
extern unsigned char _ZTIN12_GLOBAL__N_16SquareE[];
extern void *_ZTVN10__cxxabiv117__class_type_infoE[];
char _ZTS5Shape[7] = "5Shape";
extern void *_ZTVN10__cxxabiv120__si_class_type_infoE[];
char _ZTSN12_GLOBAL__N_16SquareE[24] = "N12_GLOBAL__N_16SquareE";
int main();
void Shape___Shape_3(struct Shape* p0);
void Shape___Shape_2(struct Shape* p0) { Shape___Shape_3(p0); }
void Shape___Shape(struct Shape* p0);
struct Shape* make_square(int p0);
extern void *malloc(unsigned long);
extern void free(void*);
void* operator_new(unsigned long p0) { void* p = malloc(p0); __VERIFIER_assume(p != 0); return p; }
void _anonymous_namespace___Square__Square(struct _anonymous_namespace___Square* p0, int p1);
void operator_delete(void* p0, unsigned long p1) { free(p0); }
void __cxa_pure_virtual(void) { abort(); }
void Shape__Shape(struct Shape* p0);
void _anonymous_namespace___Square___Square_2(struct _anonymous_namespace___Square* p0);
void _anonymous_namespace___Square___Square(struct _anonymous_namespace___Square* p0);
int _anonymous_namespace___Square__area___const(struct _anonymous_namespace___Square* p0);
void *_ZTV5Shape[] = { (void*)0, (void*)0, (void*)&Shape___Shape_2, (void*)&Shape___Shape, (void*)&__cxa_pure_virtual };
void *_ZTVN12_GLOBAL__N_16SquareE[] = { (void*)0, (void*)0, (void*)&_anonymous_namespace___Square___Square_2, (void*)&_anonymous_namespace___Square___Square, (void*)&_anonymous_namespace___Square__area___const };
int main() {
bb0: ;
  int __retval1;
  struct Shape* sq2;
  int a3;
  int c4 = 0;
  __retval1 = c4;
  int c5 = 3;
  struct Shape* r6 = make_square(c5);
  sq2 = r6;
  struct Shape* t7 = sq2;
  void** v8 = (void**)t7;
  void* v9 = *((void**)v8);
  int vcall12 = (int)__VERIFIER_virtual_call_int(t7, 2);
  a3 = vcall12;
  struct Shape* t13 = sq2;
  struct Shape* c14 = ((void*)0);
  _Bool c15 = ((t13 != c14)) ? 1 : 0;
  if (c15) {
    void** v16 = (void**)t13;
    void* v17 = *((void**)v16);
    __VERIFIER_virtual_call_void(t13, 1);
  }
  int t20 = a3;
  struct Shape* t21 = sq2;
  void** v22 = (void**)t21;
  void* v23 = *((void**)v22);
  int vcall26 = (int)__VERIFIER_virtual_call_int(t21, 2);
  int b27 = t20 + vcall26;
  int c28 = 18;
  _Bool c29 = ((b27 == c28)) ? 1 : 0;
  int c30 = 0;
  int c31 = 1;
  int sel32 = c29 ? c30 : c31;
  __retval1 = sel32;
  int t33 = __retval1;
  return t33;
}
void Shape___Shape_3(struct Shape* v34) {
bb35: ;
  struct Shape* this36;
  this36 = v34;
  struct Shape* t37 = this36;
  return;
}
void Shape___Shape(struct Shape* v38) {
bb39: ;
  struct Shape* this40;
  this40 = v38;
  struct Shape* t41 = this40;
  abort();
}
struct Shape* make_square(int v42) {
bb43: ;
  int side44;
  struct Shape* __retval45;
  struct _anonymous_namespace___Square* __new_result46;
  side44 = v42;
  unsigned long c47 = 16;
  void* r48 = operator_new(c47);
    struct _anonymous_namespace___Square* cast49 = (struct _anonymous_namespace___Square*)r48;
    __new_result46 = cast49;
    int t50 = side44;
    _anonymous_namespace___Square__Square(cast49, t50);
  struct _anonymous_namespace___Square* t51 = __new_result46;
  struct Shape* base52 = (struct Shape*)((char *)t51 + 0);
  __retval45 = base52;
  struct Shape* t53 = __retval45;
  return t53;
}
void _anonymous_namespace___Square__Square(struct _anonymous_namespace___Square* v54, int v55) {
bb56: ;
  struct _anonymous_namespace___Square* this57;
  int s58;
  this57 = v54;
  s58 = v55;
  struct _anonymous_namespace___Square* t59 = this57;
  struct Shape* base60 = (struct Shape*)((char *)t59 + 0);
  Shape__Shape(base60);
    void* v61 = (void*)&_ZTVN12_GLOBAL__N_16SquareE[2];
    void** v62 = (void**)t59;
    *(void**)(v62) = (void*)v61;
    int t63 = s58;
    t59->s = t63;
  return;
}
void Shape__Shape(struct Shape* v64) {
bb65: ;
  struct Shape* this66;
  this66 = v64;
  struct Shape* t67 = this66;
  void* v68 = (void*)&_ZTV5Shape[2];
  void** v69 = (void**)t67;
  *(void**)(v69) = (void*)v68;
  return;
}
void _anonymous_namespace___Square___Square_2(struct _anonymous_namespace___Square* v70) {
bb71: ;
  struct _anonymous_namespace___Square* this72;
  this72 = v70;
  struct _anonymous_namespace___Square* t73 = this72;
  {
    struct Shape* base74 = (struct Shape*)((char *)t73 + 0);
    Shape___Shape_3(base74);
  }
  return;
}
void _anonymous_namespace___Square___Square(struct _anonymous_namespace___Square* v75) {
bb76: ;
  struct _anonymous_namespace___Square* this77;
  this77 = v75;
  struct _anonymous_namespace___Square* t78 = this77;
    _anonymous_namespace___Square___Square_2(t78);
  {
    void* cast79 = (void*)t78;
    unsigned long c80 = 16;
    operator_delete(cast79, c80);
  }
  return;
}
int _anonymous_namespace___Square__area___const(struct _anonymous_namespace___Square* v81) {
bb82: ;
  struct _anonymous_namespace___Square* this83;
  int __retval84;
  this83 = v81;
  struct _anonymous_namespace___Square* t85 = this83;
  int t86 = t85->s;
  int t87 = t85->s;
  int b88 = t86 * t87;
  __retval84 = b88;
  int t89 = __retval84;
  return t89;
}
