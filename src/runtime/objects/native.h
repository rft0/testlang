#ifndef __NATIVE_H__
#define __NATIVE_H__

#include "object.h"
#include <vector>
#include <string>

// Forward decl
struct Value;

typedef Value (*NativeFn)(int argCount, Value* args);

class Native : public HeapObject {
public:
    NativeFn function;
    std::string name;

    Native(NativeFn func, const std::string& n) 
        : HeapObject(ObjectType::Native), function(func), name(n) {}
    
    std::string toString() const override {
        return "<native fn: " + name + ">";
    }
};

#endif
