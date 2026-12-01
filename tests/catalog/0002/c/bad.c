#define MAX(a, b) ({ int x_ = (a); int y_ = (b); x_ > y_ ? x_ : y_; })

int pick(int left, int right)
{
    return MAX(left, right);
}
