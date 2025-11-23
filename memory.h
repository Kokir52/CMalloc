#ifndef SNP_MEMORY_H_
#define SNP_MEMORY_H_

#include "unistd.h"
#include "stdlib.h"

namespace snp {
  class Memory
  {
  public:
    // DO NOT MODIFY
    static void *calloc(size_t num_memb, size_t size_each);
    static void *malloc(size_t size);
    static void free(void *ptr);

    // DO NOT MODIFY
    static void *_new(size_t size);
    static void _delete(void *ptr);

    static size_t total_alloc_memory() noexcept;
    static size_t block_info(int type) noexcept;

    // Feel free to add new members to this class.
    struct allocated_mem
    {
      int is_corrupted_;
      size_t memory_taken_;
      struct allocated_mem* next_;
      struct allocated_mem* previous_;
      bool is_free_;
    };
    
    static allocated_mem* head_;
    static size_t total_mem;

    static bool checkValidHeap(allocated_mem* checkr);
    static bool isThereCorruption();

  };

  // DO NOT MODIFY
  void* sbrk(intptr_t __delta);
  int brk(void* __addr);
}




// DO NOT CHANGE ANYTHING BELOW THIS LINE
void *malloc(size_t size) noexcept;
void *calloc(size_t num_memb, size_t size_each) noexcept;
void free(void *ptr) noexcept;
void* operator new(size_t size);
void operator delete(void *address ) noexcept;
void* operator new[] ( size_t size );
void operator delete[] ( void* address ) noexcept;

#endif /* SNP_MEMORY_H_ */
