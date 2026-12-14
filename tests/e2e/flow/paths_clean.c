#include <stddef.h>
int tern(const int *zzz, int nnn) { const int *got = zzz ? zzz + nnn : NULL; if (got) { return *zzz; } return 0; }
int sw(const int *ptr) { int op; if (ptr == NULL) { op = 1; } else { op = 2; } switch (op) { case 1: return 0; case 2: return *ptr; default: return 3; } }
int vv(int count) { const int *arr = NULL; int have = 0; int local = 4; if (count > 3) { arr = &local; have = 1; } int sum = 0; for (int idx = 0; idx < have; idx++) { sum += arr[idx]; } return sum; }
int grp(const int *val, const int *ptr) { if (__builtin_expect(!!(!val || !ptr), 0)) { return 0; } return *ptr + *val; }
int both(const int *val, const int *ptr) { int fine = val && ptr; if (!fine) { return 0; } return *ptr; }
struct it { struct it *pre; int idx; int max; };
struct it *rem(struct it *iter) {
    if (__builtin_expect(!!(iter && iter->pre && 0 < iter->idx && iter->idx <= iter->max), 1)) {
        return iter->pre;
    }
    return 0;
}
