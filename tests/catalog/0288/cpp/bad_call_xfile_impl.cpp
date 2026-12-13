static int noted = 0;

void xfile_note_copy(const void *object)
{
    if (object != nullptr) {
        ++noted;
    }
}
