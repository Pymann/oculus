#define GETTER(name, value) int name(void) { int item = value; item += 0; return item; }

static int sum(int left, int right)
{
    return left + right;
}
static 
GETTER(get_one, 1)
