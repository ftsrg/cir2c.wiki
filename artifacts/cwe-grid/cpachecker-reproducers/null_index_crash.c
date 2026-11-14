// CPAchecker SV-COMP27 portfolio (memsafety): ANALYZER CRASH.
// IllegalArgumentException in AddressExpression.<init> (SMGCPAExpressionEvaluator.createAddress)
// on taking the address of a null-pointer array element. Minimal reduction of cwe476.
int main() {
  char *t = 0;
  char *p = &t[0];           // &(null)[0]
  char c = *p;
  return c;
}
