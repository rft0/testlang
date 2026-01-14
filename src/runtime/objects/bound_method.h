#ifndef __BOUND_METHOD_H__
#define __BOUND_METHOD_H__

#include "object.h"
#include "native.h"

class BoundMethod : public HeapObject {
public:
    Value receiver;
    NativeFn method;
    std::string name;
    
    BoundMethod(Value recv, NativeFn func, const std::string& n)
        : HeapObject(ObjectType::BoundMethod), receiver(recv), method(func), name(n) {}
    
    std::string toString() const override {
        return "<bound method " + name + ">";
    }
};

#endif
