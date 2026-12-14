class Gauge {
public:
    explicit Gauge(int level) : level_(level) {}
    int level() const { return level_; }

private:
    int level_;
};

int method_level_later(int start)
{
    const Gauge *gauge;
    {
        Gauge local(start);
        gauge = &local;
    }
    return gauge->level();
}
