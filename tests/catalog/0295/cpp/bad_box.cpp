template <typename T>
struct Box {
    T get() const { return item; }
    void reset() { item = T(); }
    T item;
};

int peek()
{
    Box<int> box{};
    return box.get();
}
