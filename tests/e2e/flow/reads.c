int pick(int cond) { int val; if (cond) val = 1; return val; }
int both(int cond) { int val; if (cond) val = 1; else val = 2; return val; }
void fill(int *out);
int esc(void) { int val; fill(&val); return val; }
int loop(int cnt) { int sum; while (cnt--) { sum += 1; } return 0; }
