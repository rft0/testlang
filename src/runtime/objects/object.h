#ifndef __OBJECT_H__
#define __OBJECT_H__

#include "../value.h"

enum class ObjectType : uint8_t {
    Array = 0,
    String = 1,
    Native = 2,
    Map = 3,
    BoundMethod = 4,
};

class HeapObject {
public:
    ObjectType type;
    bool marked;

    HeapObject(ObjectType t) : type(t), marked(false) {}
    virtual ~HeapObject() = default;
    virtual std::string toString() const = 0;
};

#endif