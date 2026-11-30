constexpr int MAX_COUNT = 8;

enum class Mode { FAST, SLOW };

extern "C" int LEGACY_ENTRY(int value);

int limit(Mode mode)
{
    return mode == Mode::FAST ? MAX_COUNT : MAX_COUNT / 2;
}
