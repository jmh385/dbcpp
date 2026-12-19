#pragma once
namespace schema
{
    enum class FieldType {
        String = 1,
        Int,
        Boolean,
        Double
    };

    // Range based types have a total order, so a range index can serve them.
    inline bool supports_range(FieldType fieldType)
    {
        switch (fieldType)
        {
        case FieldType::Int:
        case FieldType::Double:
        case FieldType::String:
            return true;
        case FieldType::Boolean:
            return false;
        }
        return false;
    }
} // namespace schema
