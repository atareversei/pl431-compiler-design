#include "vm.h"
#include "chunk.h"
#include "common.h"
#include "compiler.h"
#include "debug.h"
#include "memory.h"
#include "object.h"
#include "table.h"
#include "value.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

VM vm;

static void reset_stack() { vm.stack_top = vm.stack; }

static void runtime_error(const char *format, ...) {
  va_list args;
  va_start(args, format);
  vfprintf(stderr, format, args);
  va_end(args);
  fputs("\n", stderr);

  size_t instruction = vm.ip - vm.chunk->code - 1;
  int line = vm.chunk->lines[instruction];
  fprintf(stderr, "[line %d] in script\n", line);
  reset_stack();
}

void vm_init() {
  reset_stack();
  vm.objects = NULL;
  table_init(&vm.globals);
  table_init(&vm.strings);
}

void vm_free() {
  table_free(&vm.globals);
  table_free(&vm.strings);
  memory_free_objects();
}

void vm_stack_push(Value value) {
  *vm.stack_top = value;
  vm.stack_top++;
}

Value vm_stack_pop() {
  vm.stack_top--;
  return *vm.stack_top;
}

static Value vm_stack_peek(int distance) { return vm.stack_top[-1 - distance]; }

static bool is_falsey(Value value) {
  return IS_NIL(value) || (IS_BOOL(value) && !(AS_BOOL(value)));
}

static void concatenate() {
  ObjString *b = AS_STRING(vm_stack_pop());
  ObjString *a = AS_STRING(vm_stack_pop());

  int length = a->length + b->length;
  char *chars = ALLOCATE(char, length + 1);
  memcpy(chars, a->chars, a->length);
  memcpy(chars + a->length, b->chars, b->length);
  chars[length] = '\0';

  ObjString *result = object_take_string(chars, length);
  vm_stack_push(OBJ_VAL(result));
}

static InterpretResult run() {
#define READ_BYTE() (*vm.ip++)
#define READ_CONSTANT() (vm.chunk->constants.values[READ_BYTE()])
#define READ_STRING() AS_STRING(READ_CONSTANT())
#define BINARY_OP(valueType, op)                                               \
  do {                                                                         \
    if (!IS_NUMBER(vm_stack_peek(0)) || !IS_NUMBER(vm_stack_peek(1))) {        \
      runtime_error("Operands must be numbers.");                              \
      return INTERPRET_RUNTIME_ERROR;                                          \
    }                                                                          \
    double b = AS_NUMBER(vm_stack_pop());                                      \
    double a = AS_NUMBER(vm_stack_pop());                                      \
    vm_stack_push(valueType(a op b));                                          \
  } while (false)

  for (;;) {
#ifdef DEBUG_TRACE_EXECUTION
    printf("          ");
    for (Value *slot = vm.stack; slot < vm.stack_top; slot++) {
      printf("[ ");
      value_print(*slot);
      printf(" ]");
    }
    printf("\n");
    debug_disassemble_instruction(vm.chunk, (int)(vm.ip - vm.chunk->code));
#endif
    uint8_t instruction;
    switch (instruction = READ_BYTE()) {
    case OP_CONSTANT: {
      Value constant = READ_CONSTANT();
      vm_stack_push(constant);
      break;
    }
    case OP_NIL: {
      vm_stack_push(NIL_VAL());
      break;
    }
    case OP_TRUE: {
      vm_stack_push(BOOL_VAL(true));
      break;
    }
    case OP_FALSE: {
      vm_stack_push(BOOL_VAL(false));
      break;
    }
    case OP_POP: {
      vm_stack_pop();
      break;
    }
    case OP_GET_LOCAL: {
      uint8_t slot = READ_BYTE();
      vm_stack_push(vm.stack[slot]);
      break;
    }
    case OP_SET_LOCAL: {
      uint8_t slot = READ_BYTE();
      vm.stack[slot] = vm_stack_peek(0);
      break;
    }
    case OP_GET_GLOBAL: {
      ObjString *name = READ_STRING();
      Value value;
      if (!table_get(&vm.globals, name, &value)) {
        runtime_error("Undefiend variable '%s'.", name->chars);
        return INTERPRET_RUNTIME_ERROR;
      }
      vm_stack_push(value);
      break;
    }
    case OP_DEFINE_GLOBAL: {
      ObjString *name = READ_STRING();
      table_set(&vm.globals, name, vm_stack_peek(0));
      vm_stack_pop();
      break;
    }
    case OP_SET_GLOBAL: {
      ObjString *name = READ_STRING();
      if (table_set(&vm.globals, name, vm_stack_pop())) {
        table_delete(&vm.globals, name);
        runtime_error("Undefined variable '%s'.", name->chars);
        return INTERPRET_RUNTIME_ERROR;
      }
      break;
    }
    case OP_EQUAL: {
      Value b = vm_stack_pop();
      Value a = vm_stack_pop();
      vm_stack_push(BOOL_VAL(value_values_equal(a, b)));
    }
    case OP_GREATER: {
      BINARY_OP(BOOL_VAL, >);
      break;
    }
    case OP_LESS: {
      BINARY_OP(BOOL_VAL, <);
      break;
    }
    case OP_ADD: {
      if (IS_STRING(vm_stack_peek(0)) && IS_STRING(vm_stack_peek(1))) {
        concatenate();
      } else if (IS_NUMBER(vm_stack_peek(0)) && IS_NUMBER(vm_stack_peek(1))) {
        double b = AS_NUMBER(vm_stack_pop());
        double a = AS_NUMBER(vm_stack_pop());
        vm_stack_push(NUMBER_VAL(a + b));
      } else {
        runtime_error("Operands must be two numbers or two strings.");
        return INTERPRET_RUNTIME_ERROR;
      }
      BINARY_OP(NUMBER_VAL, +);
      break;
    }
    case OP_SUBTRACT: {
      BINARY_OP(NUMBER_VAL, -);
      break;
    }
    case OP_MULTIPLY: {
      BINARY_OP(NUMBER_VAL, *);
      break;
    }
    case OP_DIVIDE: {
      BINARY_OP(NUMBER_VAL, /);
      break;
    }
    case OP_NOT: {
      vm_stack_push(BOOL_VAL(is_falsey(vm_stack_pop())));
      break;
    }
    case OP_NEGATE: {
      if (!IS_NUMBER(vm_stack_peek(0))) {
        runtime_error("Operand must be a number");
        return INTERPRET_RUNTIME_ERROR;
      }
      vm_stack_push(NUMBER_VAL(-AS_NUMBER(vm_stack_pop())));
      break;
    }
    case OP_PRINT: {
      value_print(vm_stack_pop());
      printf("\n");
      break;
    }
    case OP_RETURN: {
      return INTERPRET_OK;
    }
    }
  }
#undef READ_BYTE
#undef READ_CONSTANT
#undef READ_STRING
#undef BINARY_OP
}

InterpretResult vm_interpret(const char *source) {
  Chunk chunk;
  chunk_init(&chunk);

  if (!compiler_compile(source, &chunk)) {
    chunk_free(&chunk);
    return INTERPRET_COMPILE_ERROR;
  }

  vm.chunk = &chunk;
  vm.ip = vm.chunk->code;

  InterpretResult result = run();
  chunk_free(&chunk);
  return result;
}
