#include <unistd.h>
#include <stdlib.h>
#include <math.h>
#include <iostream>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <stdint.h>


#define MAX_SIZE 100000000
#define MAX_ORDER 10
#define INITIAL_SIZE 1024*128*32
#define MMAP_SIZE 128*1024

typedef struct MallocMetadata {
    size_t size;
    bool is_free;
    int index;
    MallocMetadata* next;
    MallocMetadata* prev;
    bool buddies[MAX_ORDER+1];
}meta_data;

void set_MallocMetadata(meta_data *block, size_t size, bool is_free, MallocMetadata* next, MallocMetadata* prev ){
    block->size= size;
    block->is_free= is_free;
    block->next = next;
    block->prev = prev;
}

class Map_List_block{

public:
    meta_data *first_block;
    Map_List_block():first_block(NULL){};

    void insert(meta_data *block); //done
    void remove(meta_data *block); //done
    size_t get_size_free_blocks_in_list();
    size_t get_size_free_bytes_in_list();
    size_t get_size_allocated_blocks_in_list();
    size_t get_size_allocated_bytes_in_list();


};

class Order_Array{
public:
    bool is_initial;
    MallocMetadata* array_of_free_lists[MAX_ORDER+1];

    Order_Array();
    void initial();
    void insert_to_array(meta_data* block, int order);
    void remove_from_array(meta_data* block);
    void set_index( meta_data * block,int new_index);
    void split(meta_data * block, size_t size);
    void merge(meta_data * block);
    size_t get_size_free_blocks_in_array();
    size_t get_size_free_bytes_in_array();
    size_t get_size_allocated_blocks_in_array();
    size_t get_size_allocated_bytes_in_array();


};

Map_List_block map_list_block = Map_List_block();
Order_Array order_array = Order_Array();





void Map_List_block::insert(meta_data *block){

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

void Map_List_block::remove(meta_data *block) {
    if(block->prev!= nullptr)
    {
        block->prev->next=block->next;
    }
    if(block->next!= nullptr)
    {
        block->next->prev=block->prev;
    }
    if(first_block == block)
    {
        first_block = block->next;
    }
    return;
}

size_t Map_List_block::get_size_free_blocks_in_list() {
    size_t counter = 0;
    meta_data *iter = first_block;
    while (iter != NULL)
    {
        if(iter->is_free) {
            counter++;
        }
        iter = iter->next;
    }
    return counter;
}

size_t Map_List_block::get_size_free_bytes_in_list() {
    size_t counter = 0;
    meta_data *iter = first_block;
    while (iter!= NULL)
    {
        if (iter->is_free) {
            counter += iter->size;
        }
        iter = iter->next;
    }

    return counter;
}

size_t Map_List_block::get_size_allocated_blocks_in_list() {
    size_t counter = 0;
    meta_data *iter  = first_block;
    while (iter!= NULL)
    {
        counter++;
        iter = iter->next;
    }

    return counter;

}

size_t Map_List_block::get_size_allocated_bytes_in_list() {
    size_t counter = 0;
    meta_data * iter = first_block;
    while (iter!= NULL)
    {
        counter += iter->size;
        iter = iter->next;
    }
    return counter;
}

//////////added functions//////////

Order_Array::Order_Array(){

    is_initial = true;
    array_of_free_lists[MAX_ORDER+1] = {NULL};

}

void Order_Array::initial()
{
    if(is_initial){//no free blocks, needs to allocate new one
        //printf("size of godam meta_data is %ld",sizeof (MallocMetadata));
        void* base=sbrk(0);
        uintptr_t the_adress=reinterpret_cast<uintptr_t>(base);
        uintptr_t base_res = the_adress % (INITIAL_SIZE);
        //unsigned long base_res_inverse=INITIAL_SIZE%(INITIAL_SIZE-base_res);
        base=sbrk(INITIAL_SIZE-base_res);
        base=sbrk(INITIAL_SIZE);
        for(int i=0;i<32;i++)
        {
            meta_data * allocated_block=(meta_data *)((char*)base+1024*128*i);
            allocated_block->is_free = true;
            allocated_block->size=pow(2,MAX_ORDER)*128;
            allocated_block->prev=NULL;
            allocated_block->next=NULL;
            allocated_block->index=MAX_ORDER;
            insert_to_array(allocated_block,MAX_ORDER);

        }

    }
}

void Order_Array::insert_to_array(meta_data* block, int order) {
    meta_data *curr = array_of_free_lists[order];
    meta_data *prev = nullptr;
    if (curr == nullptr) {
        array_of_free_lists[order] = block;
    } else {
        while (curr != nullptr) {
            prev = curr;
            curr = curr->next;
        }
        prev->next = block;
        block->prev = prev;
    }
}

void Order_Array::remove_from_array(meta_data* block){
    if (block == nullptr) {
        return;
    }
    if (block->prev != nullptr) {
        block->prev->next = block->next;
    }
    if (block->next != nullptr) {
        block->next->prev = block->prev;
    }
    if (array_of_free_lists[block->index] == block) {
        array_of_free_lists[block->index] = block->next;
    }
    block->next = nullptr;
    block->prev = nullptr;
}

void Order_Array::set_index( meta_data * block,int new_index){
    remove_from_array(block);
    block->index=new_index;
    if(array_of_free_lists[block->index]!= nullptr)
    {
        block->next = array_of_free_lists[block->index];
        array_of_free_lists[block->index]->prev = block;
    }
    array_of_free_lists[block->index]=block;
}



void Order_Array::split(MallocMetadata* block, size_t size){

    if(block == nullptr)
    {
        return;
    }
    block->is_free=true;
    size_t new_size=(block->size)/2;
    while(new_size>=size+sizeof(meta_data)&& block->index > 0) //check the sizeof
    {
        meta_data *new_block = (meta_data *) ((char *) block  +  new_size);
        new_block->size=new_size;
        new_block->is_free=true;
        new_block->index = block->index;
        if(block->next!= nullptr) {
            new_block->next = block->next;
        }

        new_block->prev = block;
        block->next=new_block;
        block->size = new_size;

        set_index(new_block,new_block->index-1);
        set_index(block,block->index - 1);
        new_block->buddies[new_block->index] = true;
        block->buddies[block->index] = true;
        new_size = new_size/2;
    }

}

void Order_Array::merge(meta_data * block){
    if(block == nullptr)
    {
        return;
    }

    for(int i=block->index; i < MAX_ORDER; i++)
    {
        if(!(block->buddies[i]))
        {
            return;
        }

        meta_data* buddy_block = (meta_data *)((uintptr_t)block^(block->size));
        if(buddy_block== nullptr)
        {
            return;
        }
        block->is_free=true;
        if(!buddy_block->is_free)
        {
            return;
        }
        if(buddy_block->is_free)
        {
            block->size*=2;
            set_index(block,block->index + 1);
            block->buddies[i]=false;
            remove_from_array(buddy_block);
        }
    }

}

size_t Order_Array::get_size_free_blocks_in_array() {
    size_t counter = 0;
    meta_data * iter = nullptr;
    for(int i=0; i<=MAX_ORDER; i++) {
        iter = array_of_free_lists[i];
        while (iter != NULL) {
            if (iter->is_free) {
                counter++;
            }
            iter = iter->next;
        }
    }
    return counter;
}

size_t Order_Array::get_size_free_bytes_in_array() {
    size_t counter = 0;
    meta_data* iter = NULL;
    for(int i=0; i<=MAX_ORDER; i++)
    {
         iter = array_of_free_lists[i];
        while (iter != NULL) {
            if (iter->is_free) {
                counter += (iter->size - sizeof(meta_data));
            }
            iter = iter->next;
        }
    }
    return counter;

}

size_t Order_Array::get_size_allocated_blocks_in_array() {
    size_t counter = 0;
    meta_data * iter = nullptr;
    for(int i=0; i<=MAX_ORDER; i++) {
        iter = array_of_free_lists[i];
        while (iter != NULL) {
            counter++;
            iter = iter->next;
        }
    }
    return counter;

}

size_t Order_Array::get_size_allocated_bytes_in_array() {
    size_t counter = 0;
    meta_data * iter = nullptr;
    for(int i=0; i<=MAX_ORDER;i++)
    {
        iter = array_of_free_lists[i];
        while (iter != NULL) {
            counter += (iter->size - sizeof(meta_data));
            iter = iter->next;
        }
    }
    return counter;

}





////////implementation of functions/////////////



size_t _num_free_blocks(){
    return order_array.get_size_free_blocks_in_array() + map_list_block.get_size_free_blocks_in_list();
}

size_t _num_free_bytes(){
    return order_array.get_size_free_bytes_in_array() + map_list_block.get_size_free_bytes_in_list();
}

size_t _num_allocated_blocks(){
    return order_array.get_size_allocated_blocks_in_array() + map_list_block.get_size_allocated_blocks_in_list();
}

size_t _num_allocated_bytes(){

    return order_array.get_size_allocated_bytes_in_array() + map_list_block.get_size_allocated_bytes_in_list();
}

size_t _num_meta_data_bytes(){
    return (_num_allocated_blocks() * sizeof(meta_data));
}

size_t _size_meta_data(){
    return (sizeof(meta_data));
}

void* mmap_case(size_t size){
    void* allocated_memory = mmap(NULL, size + sizeof(meta_data), PROT_READ | PROT_WRITE, MAP_ANONYMOUS | MAP_PRIVATE,
                                  -1, 0);
    if(allocated_memory == MAP_FAILED)
    {
        return NULL;
    }
    meta_data * block_to_add = (meta_data *)allocated_memory;
    block_to_add->size = size;
    block_to_add->is_free = false;
    map_list_block.insert(block_to_add);
    return (void*)((char*)allocated_memory + sizeof(meta_data));
}

//to check how to change more
void* smalloc(size_t size){
    order_array.initial();
    order_array.is_initial = false;
    if(size == 0 || size > 1e8)
        return nullptr;
    if(size > MMAP_SIZE){

        return mmap_case(size);

    }
    else { //not mmap
        int size_to_allocate = size + sizeof(meta_data);
        int index = 0;
        while (size_to_allocate > pow(2,index)*128){
            index++;
        }
        int order = index;
        while (order_array.array_of_free_lists[index] == NULL && index <= MAX_ORDER){
            index++;
        }



        bool exit = false;
        meta_data* large_enough = nullptr;
        while (order <= MAX_ORDER)
        {
            large_enough =order_array.array_of_free_lists[order];
            while(large_enough != nullptr){
                if(large_enough->is_free){
                    exit = true;
                    break;
                }
                large_enough = large_enough->next;
            }
            if(exit){
                break;
            }
            order++;
        }



        if(large_enough==NULL)
        {
            return NULL;
        }
        order_array.split(large_enough, size);
        large_enough->is_free=false;
        return (void*)((char*)large_enough + sizeof(meta_data));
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
    if(p == NULL) {
        return;
    }
    meta_data * block_to_free = (MallocMetadata*)((char*)p - sizeof(meta_data));
    if(block_to_free->size > 128 * 1024){
        map_list_block.remove(block_to_free);
        munmap((void*)block_to_free, block_to_free->size + sizeof(meta_data));
    }
    else {
        block_to_free->is_free = true;
        order_array.merge(block_to_free);
    }
    return;
}



void* srealloc(void* oldp, size_t size){

    if ( size == 0 ||size > 1e8) {
        return NULL;
    }
    if(oldp == NULL){
        return smalloc(size);
    }
    meta_data * oldp_meta_data = (meta_data *)((char*)oldp - sizeof(meta_data));
    if(oldp_meta_data->size- sizeof(meta_data)>=size)
    {
        oldp_meta_data->is_free=false;
        return oldp;
    }
    size_t psize = oldp_meta_data->size;
    if(oldp_meta_data->buddies[oldp_meta_data->index])
    {
        for(int i = oldp_meta_data->index;i<MAX_ORDER;i++)
        {
            if(!(oldp_meta_data->buddies[i]))
            {
                break;
            }
            meta_data * buddy_block = (meta_data *)((uintptr_t)oldp_meta_data^psize);
            if(!(buddy_block->is_free))
            {
                break;
            }
            psize *= 2;
            if(psize - sizeof(meta_data)>=size)
            {
                order_array.merge(oldp_meta_data);
                order_array.split(oldp_meta_data,size);
                oldp_meta_data->is_free=false;
                return (void*)((char*)oldp_meta_data+ sizeof(meta_data));
            }
        }
    }
    void* mem= smalloc(size);
    if (mem == NULL) {
        return NULL;
    }
    memmove(mem, oldp, oldp_meta_data->size);
    sfree(oldp);
    return mem;

}








