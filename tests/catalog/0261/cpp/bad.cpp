enum class Mode { off = 0, on = 1 };

Mode broken()
{
    return static_cast<Mode>(7);
}
