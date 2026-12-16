#include "memory.h"
#include "object.h"
#include "vm.h"
#include <stdlib.h>

// `reallocate` is the only place that manages the dynamic memory for all
// use cases.
//                          old_size        new_size
// Allocating new block:    0               Non-zero
// Free Allocation:         Non-zero        0
// Shrink:                  Non-zero        Smaller than old_size
// Grow:                    Non-zero        Larger than old_size
void *reallocate(void *pointer, size_t old_size, size_t new_size) {
  if (new_size == 0) {
    free(pointer);
    return NULL;
  }

  void *result = realloc(pointer, new_size);
  if (result == NULL) {
    exit(1);
  }
  return result;
}

static void free_object(Obj *object) {
  switch (object->type) {
  case OBJ_STRING: {
    ObjString *string = (ObjString *)object;
    FREE_ARRAY(char, string->chars, string->length + 1);
    FREE(ObjString, object);
    break;
  }
  }
}

void memory_free_objects() {
  Obj *object = vm.objects;
  while (object != NULL) {
    Obj *next = object->next;
    free_object(object);
    object = next;
  }
}
