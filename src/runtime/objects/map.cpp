#include "map.h"
#include "string.h"
#include <sstream>

HMap::HMap() : HeapObject(ObjectType::Map) {}

std::string HMap::toString() const {
    std::string result = "{";
    bool first = true;
    for (const auto& entry : entries) {
        if (!first) {
            result += ", ";
        }
        first = false;
        
        Value k = entry.first;
        Value v = entry.second;
        
        if (k.is<HeapObject*>() && k.as<HeapObject*>()->type == ObjectType::String) {
            result += "\"" + k.toString() + "\"";
        } else {
            result += k.toString();
        }
        
        result += ": ";
        result += v.toString();
    }
    result += "}";
    return result;
}
