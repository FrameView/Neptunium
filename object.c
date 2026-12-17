#include <stdio.h>
#include <string.h>

#include "object.h"
#include "memory.h"

#define ALLOCATE_OBJECT(vmPointer, type, objectType) \
    (type*)allocateObject(vmPointer, sizeof(type), objectType)

static Object* allocateObject(VM* vm, size_t size, ObjType type) {
    Object* object = (Object*)reallocate(NULL, 0, size);
    object->type = type;

    object->next = vm->objects;
    vm->objects = object;
    return object;
}

static ObjString* allocateString(VM* vm, char* chars, int length) {
    ObjString* string = ALLOCATE_OBJECT(vm, ObjString, OBJ_STRING);
    string->length = length;
    string->chars = chars;
    return string;
}

ObjString* takeString(VM* vm, char* chars, int length) {
    return allocateString(vm, chars, length);
}

ObjString* copyString(VM* vm, const char* chars, int length) {
    char* heapChars = ALLOCATE(char, length + 1);
    memcpy(heapChars, chars, length);
    heapChars[length] = '\0';
    return allocateString(vm, heapChars, length);
}

void printObject(Value val) {
    switch (OBJECT_TYPE(val)) {
        case OBJ_STRING:
            printf("%s", AS_CSTRING(val));
            break;
    }
}