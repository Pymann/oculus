static const double *lambda_last_sample = nullptr;

void lambda_record(double raw)
{
    auto store = [](double value) {
        double scaled = value * 0.5;
        lambda_last_sample = &scaled;
    };
    store(raw);
}
