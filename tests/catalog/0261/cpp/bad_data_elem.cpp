enum class Phase { idle = 0, run = 1, stop = 2 };

void apply(Phase phase);

void elem_apply_all()
{
    constexpr int codes[] = { 0, 1, 7 };
    for (const int code : codes) {
        apply(static_cast<Phase>(code));
    }
}
