int limit() { return 10; }

template <typename T>
struct Base { int limit() const { return 5; } };

template <typename T>
struct Derived : Base<T> {
    int get() const { return limit(); }   /* calls ::limit */
};

int use() { return Derived<int>().get(); }
