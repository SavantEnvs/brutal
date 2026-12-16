#define SQ(x) ((x)*(x))
#define ADD(a,b) a+b
struct P { int x; float y; };
static int f(int a){ return SQ(a) + ADD(1,2); }
int main(void){ struct P p = {1, 2.0f}; for(int i=0;i<10;i++){ p.x += f(i); } return p.x ? 0 : 1; }
