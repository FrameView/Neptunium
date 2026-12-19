#ifndef islet_object_h
#define islet_object_h

#include "vm.h"

#define OBJECT_TYPE(value) (AS_OBJECT(value)->type)

#define IS_STRING(value)   isObjType(value, OBJ_STRING)

#define AS_STRING(value)   ((ObjString*)AS_OBJECT(value))
#define AS_CSTRING(value)  (((ObjString*)AS_OBJECT(value))->chars)

typedef enum {
    OBJ_STRING,
} ObjType;

struct Object {
    ObjType type;
    struct Object* next;
};

struct ObjString {
    Object object;
    int length;
    char* chars;
    uint32_t hash;
};

ObjString* takeString(VM* vm, char* chars, int length);
ObjString* copyString(VM* vm, const char* chars, int length);
void printObject(Value val);

static inline bool isObjType(Value val, ObjType type) {
    return IS_OBJECT(val) && AS_OBJECT(val)->type == type;
}

#endif