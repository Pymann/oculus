class Gauge {
public:
    int neighbour() const
    {
        const int *reading = &reading_;
        return reading[1];
    }

private:
    int reading_ = 0;
    int limit_ = 100;
};

int method_probe()
{
    const Gauge gauge;
    return gauge.neighbour();
}
