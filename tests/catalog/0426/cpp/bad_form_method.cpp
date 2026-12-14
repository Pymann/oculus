class MethodSample {
public:
    explicit MethodSample(float level) : level_(level) {}

    int level_bits() const
    {
        return *reinterpret_cast<const int *>(&level_);
    }

private:
    float level_;
};

int method_bits(float level)
{
    return MethodSample(level).level_bits();
}
