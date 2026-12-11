// A class without a constructor without arguments (built through a fixture)
// and a singleton (reached through its accessor).
#ifndef STORE_HPP
#define STORE_HPP

class Arena {
public:
    explicit Arena(int size) : size_(size) {}
    int size() const { return size_; }

private:
    int size_;
};

class Store {
public:
    Store(Arena &arena, int limit) : arena_(arena), limit_(limit) {}
    int room(int wanted) const;

private:
    Arena &arena_;
    int limit_;
};

class Registry {
public:
    static Registry &instance();
    int count(int extra) const;

private:
    Registry() : base_(5) {}
    int base_;
};

int fits(const Store &store, int wanted);

#endif
