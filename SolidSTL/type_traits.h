#ifndef SOLIDSTL_TYPE_TRAITS_H_
#define SOLIDSTL_TYPE_TRAITS_H_

#include <type_traits> // 标准库介绍见博客“手搓STL之vector”

namespace solidstl
{

// 模仿C++标准库中的`std::integral_constant`，为后续的类型特性提供基础

template <class T, T v> // 模板参数：`T`是常量的类型，`v`是常量的值
struct m_integral_constant // 这是一个模板结构体，用于包装一个编译期常量
{
  static constexpr T value = v; // 成员`value`以`constexpr`修饰，表明它是一个编译期可知的常量
};

// m_bool_constant`是`m_integral_constant`的特化，专门用于布尔类型
template <bool b>
using m_bool_constant = m_integral_constant<bool, b>; // 布尔常量类型：`m_bool_constant`

// `m_true_type`和`m_false_type`是两个具体的类型别名，分别代表“真”和“假”的编译期标识。
typedef m_bool_constant<true>  m_true_type;
/*
    m_true_type实际上相当于m_integral_constant<bool, true>

    也就是模板 m_integral_constant 实例化为 <bool, true> 后的结果，是模板 m_integral_constant 传入 T=bool、v=true 后生成的模板实例

    可以写为：
    template <> //显式特化标记（虽然此处是“隐式实例化”，但逻辑上是特化后的形态）
    struct m_integral_constant<bool, true>
    {
        static constexpr bool value = true;
    };
*/
typedef m_bool_constant<false> m_false_type;

/*****************************************************************************************/
// type traits

// is_pair

// --- forward declaration begin
// 前向声明：告诉编译器solidstl::pair的存在
template <class T1, class T2>
struct pair;
// --- forward declaration end

// 主模板：默认情况下，任何类型都不是pair
template <class T>
struct is_pair : solidstl::m_false_type {};

// 模板特化：当T是solidstl::pair<T1, T2>时，判定为true
template <class T1, class T2>
struct is_pair<solidstl::pair<T1, T2>> : solidstl::m_true_type {};

/*
- 功能：在编译期判断一个类型`T`是否为`solidstl::pair`（`solidstl`命名空间下的`pair`结构体）。
- 实现逻辑：
  - 主模板`is_pair<T>`默认继承`m_false_type`，即默认认为“`T`不是`pair`”。
  - 针对`solidstl::pair<T1, T2>`的特化版本继承`m_true_type`，即当`T`是`solidstl::pair`时，判定为“是”。
- 前向声明：`pair`的声明是必要的，否则编译器无法识别`solidstl::pair<T1, T2>`这个类型。
*/

} // namespace solidstl

#endif // !SOLIDSTL_TYPE_TRAITS_H_