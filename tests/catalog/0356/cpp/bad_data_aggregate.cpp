class Sprite {
public:
    explicit Sprite(int frame) : frame_(frame) {}
    int x() const { return position_.x; }
private:
    struct Position {
        int x;
        int y;
    };
    int frame_;
    Position position_;
};
