#ifndef ENUM_OPERATORS_H
#define ENUM_OPERATORS_H

#define ENUM_OPERATOR_AND(T) \
inline constexpr T operator&(T lhs, T rhs) \
{ \
    using UnderlyingType = std::underlying_type<T>::type; \
    return T(static_cast<UnderlyingType>(lhs) & static_cast<UnderlyingType>(rhs)); \
}

#define ENUM_OPERATOR_OR(T) \
inline constexpr T operator|(T lhs, T rhs) \
{ \
    using UnderlyingType = std::underlying_type<T>::type; \
    return T(static_cast<UnderlyingType>(lhs) | static_cast<UnderlyingType>(rhs)); \
}

#define ENUM_OPERATOR_OR_EQUALS(T) \
inline constexpr T& operator|=(T& lhs, T rhs) \
{ \
    using UnderlyingType = std::underlying_type<T>::type; \
    lhs = T(static_cast<UnderlyingType>(lhs) | static_cast<UnderlyingType>(rhs)); \
    return lhs; \
}

#define ENUM_OPERATOR_AND_EQUALS(T) \
inline constexpr T& operator&=(T& lhs, T rhs) \
{ \
    using UnderlyingType = std::underlying_type<T>::type; \
    lhs = T(static_cast<UnderlyingType>(lhs) & static_cast<UnderlyingType>(rhs)); \
    return lhs; \
}

#define ENUM_OPERATOR_NOT(T) \
inline constexpr T operator~(T value) \
{ \
    using UnderlyingType = std::underlying_type<T>::type; \
    return T(~static_cast<UnderlyingType>(value)); \
}

#endif
