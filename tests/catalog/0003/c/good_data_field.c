struct window {
    int width;
    int height;
};

static struct window field_main = { 640, 480 };

static void resize(const struct window *view, int width)
{
    ((struct window *)view)->width = width;
}

void field_resize_main(void)
{
    resize(&field_main, 800);
}
