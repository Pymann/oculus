template <typename T>
int pick(T) { return 1; }

int choose(long) { return 2; }

int use() { return pick(4) + choose(3L); }
