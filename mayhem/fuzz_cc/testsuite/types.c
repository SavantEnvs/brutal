typedef unsigned long size_t;
enum E { A, B = 4, C };
union U { int i; char c[4]; };
char const *s = "hi\n";
int arr[3] = {1,2,3};
void g(int *p, size_t n){ while(n--) { *p++ = (int)n; } if (n > 2) return; else g(p, n); }
