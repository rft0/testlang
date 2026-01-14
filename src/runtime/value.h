#ifndef __VALUE_IMPL_H__
#define __VALUE_IMPL_H__

#include "base.h"

class HeapObject;

class Value {
private:
    uint64_t payload;

    static constexpr uint64_t kTagMask = 0xFFFF000000000000;
    static constexpr uint64_t kTagInt = 0x7FFD000000000000;
    static constexpr uint64_t kTagBool = 0x7FFE000000000000;
    static constexpr uint64_t kTagPtr = 0x7FFC000000000000;
    static constexpr uint64_t kTagQNaN = 0x7FF8000000000000;

public:
    Value() : payload(kTagQNaN) {}
    Value(int i) : payload(kTagInt | (uint32_t)i) {}
    Value(bool b) : payload(kTagBool | (uint32_t)b) {}

    Value(double d) {
        if (Base::isnan(d)) {
            payload = kTagQNaN;
        } else {
            payload = Base::bit_cast<uint64_t>(d);
        }
    }

    Value(HeapObject* obj) {
        uint64_t bits = (uint64_t)obj;
        payload = kTagPtr | (bits & GENMASK64(47, 0));
    }

    template <typename T>
    bool is() const {
        if constexpr (std::is_same_v<T, int> || std::is_same_v<T, Base::Integer>) {
            return (payload & kTagMask) == kTagInt;
        }

        else if constexpr (std::is_same_v<T, double> || std::is_same_v<T, Base::Double>) {
            return (payload & 0x7FFFFFFFFFFFFFFF) <= 0x7FF0000000000000;
        }

        else if constexpr (std::is_same_v<T, Base::Number>) {
            return is<int>() || is<double>();
        }

        else if constexpr (std::is_same_v<T, bool> || std::is_same_v<T, Base::Boolean>) {
            return (payload & kTagMask) == kTagBool;
        }

        else if constexpr (std::is_pointer_v<T> || std::is_same_v<T, Base::Pointer>) {
            return (payload & kTagMask) == kTagPtr;
        }

        else if constexpr (std::is_same_v<T, Base::QNaN>) {
            return (payload & kTagMask) == kTagQNaN;
        }

        else {
            static_assert(always_false_v<T>, "Base::Value.is<T>(), Type T is not supported!");
            return false;
        }
    }

    template <typename T>
    T as() const {
        if constexpr (std::is_same_v<T, int>) {
            return (int)(payload & GENMASK64(31, 0));
        }

        else if constexpr (std::is_same_v<T, bool>) {
            return (bool)(payload & 0x1);
        }

        else if constexpr (std::is_same_v<T, double>) {
            return Base::bit_cast<double>(payload);
        }

        else if constexpr (std::is_pointer_v<T>) {
            return (T)(payload & GENMASK64(47, 0));
        }

        else {
            static_assert(always_false_v<T>, "Base::Value.as<T>, Conversion to T is not supported!");
            return T{};
        }
    };

    static double ToDouble(const Value& v);
    static int ToInteger(const Value& v);
    static bool ToBoolean(const Value& v);
    
    std::string toString() const;

    bool operator==(const Value& other) const {
        return payload == other.payload;
    }

    bool operator<(const Value& other) const {
        return payload < other.payload;
    }
};

#endif