#include "builtin_methods.h"
#include "objects/array.h"
#include "objects/map.h"

// Built-in array methods
Value arrayPushNative(int argCount, Value* args) {
    if (argCount < 2) return Value();
    Value arrayVal = args[0];
    if (!arrayVal.is<HeapObject*>()) return Value();
    HeapObject* obj = arrayVal.as<HeapObject*>();
    if (obj->type != ObjectType::Array) return Value();
    
    HArray* arr = (HArray*)obj;
    arr->push(args[1]);
    return Value();  // Return nil
}

Value arrayPopNative(int argCount, Value* args) {
    if (argCount < 1) return Value();
    Value arrayVal = args[0];
    if (!arrayVal.is<HeapObject*>()) return Value();
    HeapObject* obj = arrayVal.as<HeapObject*>();
    if (obj->type != ObjectType::Array) return Value();
    
    HArray* arr = (HArray*)obj;
    if (arr->length == 0) return Value();
    return arr->pop();
}

// Built-in map methods
Value mapKeysNative(int argCount, Value* args) {
    if (argCount < 1) return Value();
    Value mapVal = args[0];
    if (!mapVal.is<HeapObject*>()) return Value();
    HeapObject* obj = mapVal.as<HeapObject*>();
    if (obj->type != ObjectType::Map) return Value();
    
    HMap* map = (HMap*)obj;
    HArray* keys = new HArray();
    for (const auto& entry : map->entries) {
        keys->push(entry.first);
    }
    return Value(keys);
}

Value mapValuesNative(int argCount, Value* args) {
    if (argCount < 1) return Value();
    Value mapVal = args[0];
    if (!mapVal.is<HeapObject*>()) return Value();
    HeapObject* obj = mapVal.as<HeapObject*>();
    if (obj->type != ObjectType::Map) return Value();
    
    HMap* map = (HMap*)obj;
    HArray* values = new HArray();
    for (const auto& entry : map->entries) {
        values->push(entry.second);
    }
    return Value(values);
}
