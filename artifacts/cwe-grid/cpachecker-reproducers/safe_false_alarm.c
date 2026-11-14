// CPAchecker SV-COMP27 portfolio (memsafety): FALSE POSITIVE.
// ASan-clean; Theta proves Safe. CPAchecker reports FALSE valid-deref reading *r after
// strlen("")+1 == 1 byte is malloc'd and memcpy'd. Minimal reduction of the tinyxml2 safe harness.
extern unsigned long strlen(const char *);
extern void *malloc(unsigned long);
extern void *memcpy(void *, const void *, unsigned long);
extern void abort(void);
char s[1];                   // the "" literal: a single NUL byte
int main() {
  unsigned long n = strlen(s);       // 0
  char *r = malloc(n + 1);           // 1 byte
  if (!r) abort();
  memcpy(r, s, n + 1);
  return r[0] == 0 ? 0 : 1;          // CPAchecker falsely flags this deref
}
