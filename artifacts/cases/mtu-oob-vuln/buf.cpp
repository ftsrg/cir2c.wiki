#include "buf.h"
#include <stdlib.h>
void Buf::init(int n) { data = (int*)malloc((unsigned long)n * sizeof(int)); len = n; }
void Buf::set(int i, int v) { data[i] = v; }
int  Buf::get(int i) { return data[i]; }          /* VULN: no bounds check */
void Buf::done() { free(data); }
