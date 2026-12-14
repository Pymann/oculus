class Meter {
public:
    int scaled(int input) const
    {
        int result;
        result = input * factor_;
        result = input + factor_;
        return result;
    }
private:
    int factor_ = 2;
};

int method_scaled(int input)
{
    return Meter().scaled(input);
}
