static int flags = 1;
#define FLAG_ON(x) (flags ? (x) : 0)

int run(int a)
{
    int sum = FLAG_ON(a);
    sum += FLAG_ON(2);
    sum += FLAG_ON(3);
    return sum;
}
