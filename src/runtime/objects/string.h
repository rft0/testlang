#ifndef __RUNTIME_STRING_H__
#define __RUNTIME_STRING_H__

#include "object.h"
#include <string>

class String : public HeapObject {
public:
    std::string value;

    String(const std::string& v) 
        : HeapObject(ObjectType::String), value(v) {}
    
    std::string toString() const override {
        return value;
    }
};

#endif
