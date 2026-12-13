enum class Mode { off = 0, on = 1 };

Mode lambda_mode()
{
    const int fallback = 9;
    auto make = [fallback]() { return static_cast<Mode>(fallback); };
    return make();
}
