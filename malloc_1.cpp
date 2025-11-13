#include <unistd.h>

void* smalloc(size_t size){
    if(size == 0 || size > 100000000)
    {
        return NULL;
    }
    void* ptr_to_program_break = sbrk(size);
    if(ptr_to_program_break == (void*)-1)
    {
        return NULL;
    }
    return ptr_to_program_break;
}
