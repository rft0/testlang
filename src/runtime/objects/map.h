#ifndef __OBJECTS_MAP_H__
#define __OBJECTS_MAP_H__

#include "object.h"
#include <map>

class HMap : public HeapObject {
public:
    HMap();
    ~HMap() override = default;

    std::map<Value, Value> entries;
    
    std::string toString() const override;
};

#endif
