#include <new> 
#include <stdlib.h> 
#include "memory.h"

namespace snp
{




// TODO Student
void *Memory::_new(size_t size) 
{ 
  //(void) size;
  void* ptr = malloc(size); 
  if (!ptr) {
      throw std::bad_alloc(); // Throw exception if allocation fails
  }
  return ptr;
  //return 0;
} 

// TODO Student
void Memory::_delete(void * p) 
{ 
  free(p);
  //(void) p;
} 





}
