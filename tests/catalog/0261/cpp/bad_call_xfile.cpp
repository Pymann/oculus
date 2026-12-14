enum class Priority { low = 0, normal = 1, urgent = 2 };

int xfile_priority_code();

Priority xfile_priority()
{
    return static_cast<Priority>(xfile_priority_code());
}
