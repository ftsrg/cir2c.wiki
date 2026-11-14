#include "buf.h"
#include <stdlib.h>
void Buf::init(int n) { data = (int*)malloc((unsigned long)n * sizeof(int)); len = n; }
void Buf::set(int i, int v) { if (i >= 0 && i < len) data[i] = v; }
int  Buf::get(int i) { if (i < 0 || i >= len) return 0; return data[i]; }   /* FIX */
void Buf::done() { free(data); }
