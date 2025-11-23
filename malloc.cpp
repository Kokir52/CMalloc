// This should have all the imports you need.
#include <pthread.h>
#include "memory.h"
#include <new>
#include "string.h"

#define MEMLIST_SIZE sizeof(MemoryList)

namespace snp
{
// TODO Student

Memory::allocated_mem* Memory::head_ = NULL; // linked list containing all allocations
size_t Memory::total_mem = 0;
pthread_mutex_t malloc_lock;
size_t mutex_initialized = 0;


bool Memory::isThereCorruption() {

  pthread_mutex_lock(&malloc_lock);
  if (head_ == NULL)
  {
    pthread_mutex_unlock(&malloc_lock);
    return false;
  }
  
  allocated_mem* current = head_;
  while(current->next_ != NULL)
  {
    current = current->next_;
    if (current->is_corrupted_ != 0)
    {
      pthread_mutex_unlock(&malloc_lock);
      return true;
    }
  }

  pthread_mutex_unlock(&malloc_lock);
  return false;
}


bool Memory::checkValidHeap(allocated_mem* checkr) {
  // Check if the address is in the heap range
  allocated_mem *scroller = head_;
  if (scroller == NULL)
  {
    return false;
  }
  

  while (scroller != NULL)
  {
    if (checkr == scroller)
    {
      return true;
    }
    scroller = scroller->next_;
  }
  
  return false;
}


void *Memory::malloc(size_t size)
{

  if (mutex_initialized == 0)
  {
    pthread_mutex_init(&malloc_lock, NULL);
    mutex_initialized = 1;
  }
  
  allocated_mem *new_block = NULL;

  if (isThereCorruption() == true)
  {
    exit(-1);
  }

  pthread_mutex_lock(&malloc_lock);

  if (head_ == NULL)
  {

    new_block = (allocated_mem*) sbrk(size + sizeof(allocated_mem));
    if (new_block == (void *)-1) { // checks if sbrk returned successfully
      pthread_mutex_unlock(&malloc_lock);
      return NULL; // sbrk failed
    }

    new_block->is_corrupted_ = 0;
    new_block->memory_taken_ = size;
    new_block->is_free_ = 0;
    new_block->next_ = NULL;
    new_block->previous_ = NULL;

    Memory::total_mem += size;
    head_ = new_block;
    pthread_mutex_unlock(&malloc_lock);
    return (void *)((char*)new_block + sizeof(allocated_mem)); // returns pointer to allocated memory
  }
  
  
  allocated_mem *current = head_;
  while (current) { // checks whether there is a free-d block that our new block can slot into
      
      if (current->is_free_ && current->memory_taken_ >= size) {
          new_block = current;
          break;
      }

      if (current->next_ == NULL)
      {
        break;
      }
      
      current = current->next_;
  }

  if (new_block == NULL)
  {

    new_block = (allocated_mem*) sbrk(size + sizeof(allocated_mem));
    if (new_block == (void *)-1) { // checks if sbrk returned successfully
      pthread_mutex_unlock(&malloc_lock);
      return NULL; // sbrk failed
    }
    
    new_block->is_corrupted_ = 0;
    new_block->memory_taken_ = size;
    new_block->is_free_ = 0;
    new_block->next_ = NULL;
    
    current->next_ = new_block;
    new_block->previous_ = current;

  } else
  {
    if (current->memory_taken_ > size + sizeof(allocated_mem)) { // split the freed block into the size we need and leave the rest in split_block
      allocated_mem *split_block = (allocated_mem *)((char *)current + sizeof(allocated_mem) + size);
      
      split_block->memory_taken_ = new_block->memory_taken_ - size - sizeof(allocated_mem);
      split_block->is_corrupted_ = 0;
      split_block->is_free_ = 1;
      split_block->next_ = current->next_;
      split_block->previous_ = current;

      if (split_block->next_ != NULL)
      {
        split_block->next_->previous_ = split_block;
      }
      
      current->memory_taken_ = size;
      current->next_ = split_block;

    }

    current->is_free_ = false;
    total_mem += size;
    pthread_mutex_unlock(&malloc_lock);
    return (void*)((char*)current+sizeof(allocated_mem));
  }


  Memory::total_mem += size;
  pthread_mutex_unlock(&malloc_lock);
  return (void *)((char*)new_block + sizeof(allocated_mem)); // returns pointer to allocated memory

  //return 0;
}

void Memory::free(void *ptr)
{

  //(void) ptr;
  if (isThereCorruption() == true)
  {
    exit(-1);
  } 

  if (ptr == NULL)
  {
    return;
  }

  pthread_mutex_lock(&malloc_lock);
  allocated_mem *mem_block = (allocated_mem *)((char *)ptr - sizeof(allocated_mem));//hmmm

  if (!checkValidHeap(mem_block)) {//hmmm
    pthread_mutex_unlock(&malloc_lock);
    exit(-1);
  }

  if (mem_block->is_free_ == true)
  {
    pthread_mutex_unlock(&malloc_lock);
    exit(-1); 
  }
  

  mem_block->is_free_ = true;


  if(mem_block->next_ != NULL) {

      if (mem_block->next_->is_free_ == 1)
      {
        // merge blocks
        mem_block->memory_taken_ = mem_block->memory_taken_ + mem_block->next_->memory_taken_ + sizeof(allocated_mem);
        mem_block->next_ = mem_block->next_->next_;
        if (mem_block->next_ != NULL)
        {
          mem_block->next_->previous_ = mem_block;
        }
      
      }

      if ((mem_block == head_) && (mem_block->next_ == NULL))
      {
        // we only allocated one block and are now freeing it
        brk(head_);
        head_ = NULL;
        pthread_mutex_unlock(&malloc_lock);
        mutex_initialized = 0;
        return;
      } 

      if (mem_block != head_)
      {
        allocated_mem* previous = mem_block->previous_;
    
        if (previous->is_free_ == 1) // previous block is also free
        {
          // merge blocks
          previous->memory_taken_ = previous->memory_taken_ + mem_block->memory_taken_ + sizeof(allocated_mem);
          previous->next_ = mem_block->next_;
        
        }

        if ((previous == head_) && (previous->next_ == NULL))
        {
          brk(head_);
          head_ = NULL;
          pthread_mutex_unlock(&malloc_lock);
          mutex_initialized = 0;
          return;
        } else if (previous->next_ != NULL)
        {
          previous->next_->previous_ = previous;
        }
      
      }
    } else {
      if (mem_block == head_)
      {
        brk(head_);
        head_ = NULL;
        mutex_initialized = 0;
      } else {

        allocated_mem* previous = mem_block->previous_;

        if (previous->is_free_ == 1) {
          previous->memory_taken_ = previous->memory_taken_ + mem_block->memory_taken_ + sizeof(allocated_mem);
          previous->next_ = mem_block->next_;
        

          if (previous == head_) {
            brk(head_);
            head_ = NULL;
            mutex_initialized = 0;
          } else if (previous->next_ != NULL) {
            previous->next_->previous_ = previous;
          }
        
        } else {
          mem_block->is_free_ = 1;
        }
      }
  }
  pthread_mutex_unlock(&malloc_lock);
  return;

}

void *Memory::calloc(size_t num_memb, size_t size_each)
{
  //(void) num_memb;
  //(void) size_each;

  void* ptr = std::malloc(num_memb * size_each);

  if (ptr != nullptr)
  {
    // Initialize allocated memory to 0
    char* char_ptr = static_cast<char*>(ptr);
    for (size_t i = 0; i < (num_memb * size_each); ++i)
    {
      char_ptr[i] = 0;
    }
  }

  return ptr;
}

size_t Memory::total_alloc_memory() noexcept
{
  //return 0;
  pthread_mutex_lock(&malloc_lock);
  size_t total_memory = Memory::total_mem;
  pthread_mutex_unlock(&malloc_lock);
  return total_memory;
}


size_t Memory::block_info(int type) noexcept
{
  //(void) type;
   

  if (head_ == NULL)
  {
    return 0;
  }
  pthread_mutex_lock(&malloc_lock);
  allocated_mem* ptr = head_;

  if (type == 0)
  {
    while (ptr != NULL)
    {
      if (ptr->is_free_ == false)
      {
        pthread_mutex_unlock(&malloc_lock);
        return (size_t)((char *) ptr + sizeof(allocated_mem));
      }
      if (ptr->next_ == NULL)
      {
        break;
      }
      ptr = ptr->next_;
    }

  } else
  {
    while (ptr != NULL)
    {
      if (ptr->is_free_ == false)
      {
        pthread_mutex_unlock(&malloc_lock);
        return ptr->memory_taken_;
      }
      if (ptr->next_ == NULL)
      {
        break;
      }
      ptr = ptr->next_;
    }
    
  }
  pthread_mutex_unlock(&malloc_lock);
  return 0;

  //return 0;
}








// TODO Student End
}
