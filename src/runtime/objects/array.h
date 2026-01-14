#ifndef __OBJECTS_ARRAY_H__
#define __OBJECTS_ARRAY_H__

#include "object.h"

class HArray : public HeapObject {
public:
    HArray();
    HArray(size_t size);
    
    ~HArray();

    void insert(size_t index, const Value& v);
    void remove(size_t index);

    void push(const Value& v);
    Value pop(size_t index);
    Value pop();

    size_t length;
    size_t size;
    Value* elements;
    
    std::string toString() const override;
};

#endif