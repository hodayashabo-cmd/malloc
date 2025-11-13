#include <unistd.h>
#include <cstring>

#define MAX_SIZE 100000000

typedef struct MallocMetadata {
    size_t size;
    bool is_free;
    MallocMetadata* next;
    MallocMetadata* prev;
    void set_MallocMetadata(size_t _size, bool _is_free, MallocMetadata* _next = nullptr, MallocMetadata* _prev = nullptr){
        size=_size;
        is_free= _is_free;
        next =_next;
        prev = _prev;
    }
}meta_data;

void set_MallocMetadata(meta_data *block, size_t size, bool is_free, MallocMetadata* next, MallocMetadata* prev ){
    block->size= size;
    block->is_free= is_free;
    block->next = next;
    block->prev = prev;
}
class List_block{
private:
    meta_data *first_block;
public:
    List_block():first_block(NULL){};
   /* void* insert_and_allocate(size_t size);
    void remove(void *ptr);
    void* reallocate(void* old_ptr, size_t size);
*/

    void insert(meta_data *block); //maayan
    void set_to_free(void *ptr);//hodaya
    void* allocate(size_t size);//maayan

    size_t get_size_free_blocks();//maayan
    size_t get_size_free_bytes();//hodaya
    size_t get_num_blocks();//maayan
    size_t get_num_bytes();//hodaya

};


//NEED TO CHECK
void List_block::insert(meta_data *block){
    meta_data* iter = first_block;
    meta_data* temp = NULL;
    while(iter != NULL){
        temp = iter;
        iter = iter->next;
    }
    if(temp == NULL){
        first_block = block;
    } else {
        temp->next = block;
        block->prev = temp;
    }
}


void* List_block::allocate(size_t size){
    meta_data *iter = first_block;

    while(iter != NULL){
        if(iter->is_free && size <= iter->size){
            iter->is_free = false;
            return iter;
        }
        iter = iter->next;
    }
    size_t size_to_allocate = size + sizeof(meta_data);
    void* pb = sbrk(size_to_allocate);
    if(pb == (void*)-1) {
        return NULL;
    }
    meta_data* new_block = (meta_data*)pb;
    set_MallocMetadata(new_block, size , false , NULL, NULL);
    insert(new_block);
    return pb;

}


size_t List_block::get_size_free_blocks(){
    meta_data* ptr = first_block;
    size_t size = 0;
    while(ptr != NULL){
        if(ptr -> is_free){
            size ++;
        }
        ptr = ptr -> next;
    }

    return size;
}

size_t List_block::get_num_blocks(){
    meta_data* ptr = first_block;
    size_t size = 0;
    while(ptr != NULL){
        size ++;
        ptr = ptr -> next;
    }

    return size;
}

void List_block::set_to_free(void *ptr)
{
    if(ptr == nullptr)
    {
        return;
    }
    meta_data* meta_data_ptr = (meta_data*)((char*)ptr - sizeof(meta_data));
    meta_data_ptr->is_free = true;
    return;
}

size_t List_block::get_size_free_bytes()
{
    meta_data *ptr = first_block;
    size_t bytes = 0;
    while(ptr != nullptr)
    {
        if(ptr->is_free)
        {
            bytes += ptr->size;
        }
        ptr = ptr->next;
    }
    return bytes;
}

size_t List_block::get_num_bytes()
{
    meta_data *ptr = first_block;
    size_t bytes = 0;
    while(ptr != nullptr)
    {
        bytes += ptr->size;
        ptr = ptr->next;
    }
    return bytes;
}




//implementation of the Block List
List_block listBlock = List_block();


size_t _num_free_blocks(){
    return listBlock.get_size_free_blocks();
}

size_t _num_free_bytes(){
    return listBlock.get_size_free_bytes();
}

size_t _num_allocated_blocks(){
    return listBlock.get_num_blocks();
}

size_t _num_allocated_bytes(){
    return listBlock.get_num_bytes();
}

size_t _num_meta_data_bytes(){
    return (listBlock.get_num_blocks() * sizeof(meta_data));
}

size_t _size_meta_data(){ //changed by hodaya
    return (sizeof(meta_data));
}


void* smalloc(size_t size){
    if(size == 0 || size > MAX_SIZE){
        return NULL;
    }
    void* alloc = listBlock.allocate(size);
    if(alloc == NULL){
        return NULL;
    }else{
        return( (char*)(alloc) + sizeof(meta_data));
        //NEED TO CHECK WHY TO CAST TO CHAR*
    }
}



void* scalloc(size_t num, size_t size)
{
    if (size == 0 || num == 0 || size*num > MAX_SIZE)
    {
        return NULL;
    }
    void* ptr = smalloc(size*num);
    if(ptr == nullptr)
    {
        return NULL;
    }
    memset(ptr, 0, num * size);
    return ptr;
}


void sfree(void* p)
{
  if(p == nullptr)
  {
      return;
  }
  listBlock.set_to_free(p);
}



void* srealloc(void* oldp, size_t size){
    if(size == 0 || size > MAX_SIZE){
        return NULL;
    }
    if(oldp == NULL){
        return smalloc(size);
    }

    meta_data* old = (meta_data *)((char*)oldp - sizeof(meta_data));
    if(size <= old -> size){
        return oldp;
    }

    void* to_copy_in = smalloc(size);
    if(to_copy_in == NULL){
        return NULL;
    }
    memcpy(to_copy_in, oldp, old->size);
    sfree(oldp);
    return to_copy_in;


}








