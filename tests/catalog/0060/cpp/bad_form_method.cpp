class Gauge {
public:
    int level(bool ready) const
    {
        int reading;
        if (ready) {
            reading = base_;
        }
        return reading;
    }
private:
    int base_ = 0;
};

int method_level(bool ready)
{
    return Gauge().level(ready);
}
