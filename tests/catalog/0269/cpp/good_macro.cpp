#define CPU_PAUSE() asm("pause")

namespace example {

void pause_cpu()
{
    CPU_PAUSE();
}

}  // namespace example
