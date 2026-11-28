namespace example {

void pause_cpu()
{
    asm("pause");
}

}  // namespace example
