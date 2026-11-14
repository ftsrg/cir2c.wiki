// CPAchecker SV-COMP27 portfolio (memsafety): FALSE NEGATIVE.
// strlen on a non-null-terminated array reads past its end (ASan: stack-buffer-overflow),
// but CPAchecker reports TRUE. Minimal reduction of the tinyxml2 cwe121 harness.
extern unsigned long strlen(const char *);
int main() {
  char b[1] = {0x61};        // no terminating NUL
  return (int) strlen(b);    // scans b[1], b[2], ... out of bounds
}
