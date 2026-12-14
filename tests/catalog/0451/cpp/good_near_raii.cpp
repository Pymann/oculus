#include <random>

class Dice {
public:
    Dice() : engine_(std::random_device{}()) {}
    int roll()
    {
        std::uniform_int_distribution<int> die(1, 6);
        return die(engine_);
    }
private:
    std::mt19937 engine_;
};

static int roll_once()
{
    Dice dice;
    return dice.roll();
}
