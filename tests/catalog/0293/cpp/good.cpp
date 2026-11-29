int limit() { return 10; }

template <typename T>
struct Base { int limit() const { return 5; } int size = 1; };

template <typename T>
struct Derived : Base<T> {
    using Base<T>::size;
    int get() const { return this->limit() + size; }
};

int use() { return Derived<int>().get(); }
