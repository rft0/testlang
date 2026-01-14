#include "value.h"
#include "objects/object.h"

double Value::ToDouble(const Value& v) {
    if (v.is<int>()) {
        return (double)v.as<int>();
    }

    else if (v.is<double>()) {
        return v.as<double>();
    }

    else if (v.is<bool>()) {
        return v.as<bool>() ? 1.0 : 0.0;
    }
    
    else {
        static_assert("Unsupported type conversion.");
        return 0.0;
    }
}

bool Value::ToBoolean(const Value& v) {
    if (v.is<int>()) {
        return v.as<int>() != 0;
    }

    else if (v.is<double>()) {
        return v.as<double>() != 0.0;
    }

    else if (v.is<bool>()) {
        return v.as<bool>();
    }
    
    else {
        static_assert("Unsupported type conversion.");
        return false;
    }
}

int Value::ToInteger(const Value& v) {
    if (v.is<int>()) {
        return v.as<int>();
    }

    else if (v.is<double>()) {
        return (int)v.as<double>();
    }

    else if (v.is<bool>()) {
        return v.as<bool>() ? 1 : 0;
    }
    
    else {
        static_assert("Unsupported type conversion.");
        return 0;
    }
}
#include <sstream>

std::string Value::toString() const {
    if (is<int>()) {
        return std::to_string(as<int>());
    } else if (is<double>()) {
        double d = as<double>();
        if ((int)d == d) {
            return std::to_string((int)d);
        }
        std::ostringstream ss;
        ss << d;
        return ss.str();
    } else if (is<bool>()) {
        return as<bool>() ? "true" : "false";
    } else if (is<Base::QNaN>()) {
        return "nil";
    } else if (is<HeapObject*>()) {
        return as<HeapObject*>()->toString();
    }
    return "unknown";
}
