namespace example {

struct Sink {
    Sink() = default;
    Sink(const Sink &) = delete;
    Sink(Sink &&) = delete;
    Sink &operator=(const Sink &) = delete;
    Sink &operator=(Sink &&) = delete;
    virtual ~Sink() = default;
    virtual void put(int value) = 0;
};

struct Null : Sink {
    void put(int) override {}
};

struct Counter : Sink {
    int total = 0;
    void put(int value) override { total += value; }   // value used in one override
};

}  // namespace example
