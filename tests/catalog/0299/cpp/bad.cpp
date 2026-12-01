template <typename T>
int pick(T) { return 1; }

int pick(long) { return 2; }

int use() { return pick(3L) + pick(4); }
