// Pointer casts in the patterns of class and function templates. A member of a
// class template has a type that is not dependent (`char raw[8]`) while the
// record is: asking Clang for the member's alignment there built the layout of
// the dependent record and recursed until the stack overflowed (seen on LLVM's
// ErrorOr<T>, included by AIML's compiler sources). Oculus must finish this unit.
#include <cstddef>

template <class T> struct Storage {
    alignas(8) char raw[sizeof(long)];
    struct Inner {
        char bytes[8];
    } inner;
    long *as_long() { return reinterpret_cast<long *>(&raw); }
    long *inner_long() { return reinterpret_cast<long *>(&inner.bytes); }
    long *arrow_long() { return reinterpret_cast<long *>(&this->inner); }
    T value;
};

template <class T> long *local_cast() {
    alignas(T) static char buf[16];
    alignas(8) static char fixed[16];
    long *one = reinterpret_cast<long *>(buf);
    return one + (reinterpret_cast<long *>(fixed) - one);
}

int main() {
    Storage<int> storage;
    return storage.as_long() == local_cast<long>() ? 0 : 1;
}
