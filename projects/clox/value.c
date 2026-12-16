#include <stdio.h>
#include <string.h>

#include "memory.h"
#include "object.h"
#include "value.h"

void value_init_array(ValueArray *array) {
  array->values = NULL;
  array->cap = 0;
  array->len = 0;
}

void value_write_array(ValueArray *array, Value value) {
  if (array->cap < array->len + 1) {
    int old_cap = array->cap;
    array->cap = GROW_CAPACITY(old_cap);
    array->values = GROW_ARRAY(Value, array->values, old_cap, array->cap);
  }

  array->values[array->len] = value;
  array->len++;
}

void value_free_array(ValueArray *array) {
  FREE_ARRAY(Value, array->values, array->cap);
  value_init_array(array);
}

void value_print(Value value) {
  switch (value.type) {
  case VAL_BOOL:
    printf(AS_BOOL(value) ? "true" : "false");
    break;
  case VAL_NIL:
    printf("nil");
    break;
  case VAL_NUMBER:
    printf("%g", AS_NUMBER(value));
    break;
  case VAL_OBJ:
    object_print(value);
    break;
  }
}

bool value_values_equal(Value a, Value b) {
  if (a.type != b.type) {
    return false;
  }

  switch (a.type) {
  case VAL_BOOL:
    return AS_BOOL(a) == AS_BOOL(b);
  case VAL_NIL:
    return true;
  case VAL_NUMBER:
    return AS_NUMBER(a) == AS_NUMBER(b);
  case VAL_OBJ: {
    ObjString *a_string = AS_STRING(a);
    ObjString *b_string = AS_STRING(b);
    return a_string->length == b_string->length &&
           memcmp(a_string->chars, b_string->chars, a_string->length) == 0;
  }
  default:
    return false; // Unreachable.
  }
}
