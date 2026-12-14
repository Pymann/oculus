#include <random>

class Deck {
public:
    Deck() : engine_(12345U) {}
    int draw()
    {
        std::uniform_int_distribution<int> card(0, 51);
        return card(engine_);
    }
private:
    std::mt19937 engine_;
};

int method_draw()
{
    Deck deck;
    return deck.draw();
}
