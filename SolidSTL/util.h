#ifndef MYTINYSTL_UTIL_H_
#define MYTINYSTL_UTIL_H_

// 这个文件包含一些通用工具，包括 move, forward, swap 等函数，以及 pair 等 

#include <cstddef>

#include "type_traits.h"

namespace solidstl
{

// move

template <class T>
typename std::remove_reference<T>::type&& move(T&& arg) noexcept // typename 是告诉编译器 std::remove_reference<T>::type&& 是一个类型名
{
  // 去掉T的引用类型然后加上两个&变成右值引用然后再强转arg的类型
  return static_cast<typename std::remove_reference<T>::type&&>(arg); // static_cast<目标类型>(表达式)，用于在**编译时**执行类型转换，类似 C 语言的隐式转换或显式强制转换，但更规范
}

// forward
/*
    这里是对forward做了一个重载，一般在使用forward之前我们通过万能引用先获取了对应的左值引用或者右值引用。
    比如T&& param，但是就算param是一个右值引用类型的变量，它有名字，就是一个左值，所以调用forward<T>(param)时，
    使用的还是第一个重载，因为只有第一个重载的typename std::remove_reference<T>::type&这个左值引用可以匹配左值。
    
    只有在foward<T>(右值)时会匹配第二个重载，且这里的T是左值引用类型时编译时会错误。
*/
template <class T>
T&& forward(typename std::remove_reference<T>::type& arg) noexcept
{
  return static_cast<T&&>(arg);
}

template <class T>
T&& forward(typename std::remove_reference<T>::type&& arg) noexcept
{
  static_assert(!std::is_lvalue_reference<T>::value, "bad forward"); // 强制检查模板参数T不能是左值引用类型（T&）。若违反，编译时会触发断言错误，防止错误地将右值转发为左值。
  return static_cast<T&&>(arg);
}

// swap
/*
    利用`move`实现高效交换，避免三次拷贝（仅三次移动）。
*/
template <class Tp>
void swap(Tp& lhs, Tp& rhs)
{
  auto tmp(solidstl::move(lhs));
/*
    如果自定义类型Tp定义了移动构造函数:
    此时tmp的初始化形式为Tp tmp(Tp&&)，
    会优先匹配移动构造函数，触发 “移动拷贝”—— 即通过移动构造函数将lhs的资源（如堆内存、文件句柄等）转移到tmp中，避免深拷贝，提升性能

    如果自定义类型Tp没有定义移动构造函数，但定义了拷贝构造函数：
    此时右值引用（Tp&&）可以隐式转换为const Tp&（常量左值引用），tmp的初始化会匹配拷贝构造函数Tp tmp(const Tp&)，触发 “拷贝构造”（而非移动）。

    如果自定义类型Tp既没有移动构造也没有拷贝构造：
    编译器会生成默认的移动构造函数（C++11 及以上），此时tmp的初始化会调用默认移动构造函数，
    执行 “浅拷贝”（对基本类型成员直接复制，对指针成员仅复制地址，可能导致资源管理问题）。

    当Tp是基本类型（如int）时:
    solidstl::move(lhs)将int&（左值）转换为int&&（右值引用），但这仅改变值类别，不影响实际数据。
    auto tmp(...)的初始化会直接将lhs的值复制到tmp中（与int tmp = lhs的效果完全一致）。

    也就是说，只讨论自定义类型，如果类型没有定义移动构造，那么性能和不使用move一样
*/
  lhs = solidstl::move(rhs);
  rhs = solidstl::move(tmp);
}

// 交换两个迭代器范围内的元素（如两个数组的对应元素）。第一个范围由 [first1, last1) 定义，第二个范围从 first2 开始，长度与第一个范围相同。
template <class ForwardIter1, class ForwardIter2>
ForwardIter2 swap_range(ForwardIter1 first1, ForwardIter1 last1, ForwardIter2 first2)
{
  for (; first1 != last1; ++first1, (void) ++first2)
    solidstl::swap(*first1, *first2);
  return first2;
}

// 重载数组类型的`swap`，通过`swap_range`交换整个数组。
template <class Tp, size_t N>
void swap(Tp(&a)[N], Tp(&b)[N])
{
  solidstl::swap_range(a, a + N, b);
}

// --------------------------------------------------------------------------------------
// pair

// 结构体模板 : pair
// 两个模板参数分别表示两个数据的类型
// 用 first 和 second 来分别取出第一个数据和第二个数据
template <class Ty1, class Ty2>
struct pair
{
  typedef Ty1    first_type; // 第一个元素类型
  typedef Ty2    second_type; // 第二个元素类型

  first_type first;    // 保存第一个数据
  second_type second;  // 保存第二个数据

  // 构造函数（多版本重载）

  // default constructiable 默认构造,仅当两个模板元素类型都可默认构造时启用
  template <class Other1 = Ty1, class Other2 = Ty2,
    typename = typename std::enable_if<
    std::is_default_constructible<Other1>::value &&
    std::is_default_constructible<Other2>::value, void>::type>
    constexpr pair() // 构造函数关键字constexpr,表示该构造函数可以在编译期执行
    : first(), second()
  {
  }

  // implicit constructiable for this type  可隐式转换同类型参数构造
  // 带条件的拷贝构造函数模板，仅当模板参数满足，
  // 允许通过 Ty1 和 Ty2 类型（或可隐式转换为它们的类型）的参数构造 pair 对象
  template <class U1 = Ty1, class U2 = Ty2,
    typename std::enable_if<
    std::is_copy_constructible<U1>::value && // std::is_copy_constructible<U> 判断类型 U 是否有可用的拷贝构造函数
    std::is_copy_constructible<U2>::value &&
    std::is_convertible<const U1&, Ty1>::value && // std::is_convertible<From, To> 判断 From 类型是否可隐式转换为 To 类型
    std::is_convertible<const U2&, Ty2>::value, int>::type = 0>
    // 当条件为 true 时，std::enable_if<..., int>::type 是 int 类型，因此模板参数等价于 int = 0（合法的默认参数）。
    // 当条件为 false 时，::type 不存在，模板参数声明无效，触发 SFINAE，该构造函数被编译器忽略。
    constexpr pair(const Ty1& a, const Ty2& b)
    : first(a), second(b)
  {
  }

  // explicit constructible for this type 不可隐式转换同类型参数构造
  // 仅当 U1 或 U2 不能隐式转换为 Ty1 或 Ty2 时启用
  template <class U1 = Ty1, class U2 = Ty2,
    typename std::enable_if<
    std::is_copy_constructible<U1>::value &&
    std::is_copy_constructible<U2>::value &&
    (!std::is_convertible<const U1&, Ty1>::value ||
     !std::is_convertible<const U2&, Ty2>::value), int>::type = 0>
    explicit constexpr pair(const Ty1& a, const Ty2& b) // explicit 修饰，只能显式调用，禁止隐式转换；
    : first(a), second(b)
  {
  }
  // 拷贝构造函数显式默认化声明,编译器生成默认版本
  pair(const pair& rhs) = default; 
  
  // 移动构造函数显式默认化声明,编译器生成默认版本
  pair(pair&& rhs) = default; 

  // implicit constructiable for other type
  // 用任意类型 Other1 和 Other2 的参数（左值或右值）构造 pair 对象，只要这些参数能安全地构造并隐式转换为 Ty1 和 Ty2 类型
  template <class Other1, class Other2,
    typename std::enable_if<
    std::is_constructible<Ty1, Other1>::value &&
    std::is_constructible<Ty2, Other2>::value &&
    std::is_convertible<Other1&&, Ty1>::value &&
    std::is_convertible<Other2&&, Ty2>::value, int>::type = 0>
    constexpr pair(Other1&& a, Other2&& b)
    : first(solidstl::forward<Other1>(a)), // 通过完美转发（perfect forwarding）优化性能，避免不必要的拷贝。
    second(solidstl::forward<Other2>(b))
  {
  }

  // explicit constructiable for other type
  // 可以安全构造但不能隐式转换的需要显式调用
  template <class Other1, class Other2,
    typename std::enable_if<
    std::is_constructible<Ty1, Other1>::value &&
    std::is_constructible<Ty2, Other2>::value &&
    (!std::is_convertible<Other1, Ty1>::value ||
     !std::is_convertible<Other2, Ty2>::value), int>::type = 0>
    explicit constexpr pair(Other1&& a, Other2&& b)
    : first(solidstl::forward<Other1>(a)),
    second(solidstl::forward<Other2>(b))
  {
  }

  // implicit constructiable for other pair
  // 从其他 pair 的 const 左值引用隐式构造
  template <class Other1, class Other2,
    typename std::enable_if<
    std::is_constructible<Ty1, const Other1&>::value && // Ty1可由const Other1&构造
    std::is_constructible<Ty2, const Other2&>::value && // Ty2可由const Other2&构造
    std::is_convertible<const Other1&, Ty1>::value && // const Other1&可隐式转换为Ty1
    std::is_convertible<const Other2&, Ty2>::value, int>::type = 0> // const Other2&可隐式转换为Ty2
    constexpr pair(const pair<Other1, Other2>& other)
    : first(other.first),
    second(other.second)
  {
  }

  // explicit constructiable for other pair
  // 从其他 pair 的 const 左值引用显式构造
  template <class Other1, class Other2,
    typename std::enable_if<
    std::is_constructible<Ty1, const Other1&>::value &&
    std::is_constructible<Ty2, const Other2&>::value &&
    (!std::is_convertible<const Other1&, Ty1>::value ||
     !std::is_convertible<const Other2&, Ty2>::value), int>::type = 0>
    explicit constexpr pair(const pair<Other1, Other2>& other)
    : first(other.first),
    second(other.second)
  {
  }

  // implicit constructiable for other pair
  // 从其他 pair 的右值引用隐式构造
  template <class Other1, class Other2,
    typename std::enable_if<
    std::is_constructible<Ty1, Other1>::value &&
    std::is_constructible<Ty2, Other2>::value &&
    std::is_convertible<Other1, Ty1>::value &&
    std::is_convertible<Other2, Ty2>::value, int>::type = 0>
    constexpr pair(pair<Other1, Other2>&& other)
    : first(solidstl::forward<Other1>(other.first)),
    second(solidstl::forward<Other2>(other.second))
  {
  }

  // explicit constructiable for other pair
  // 从其他 pair 的右值引用显示构造
  template <class Other1, class Other2,
    typename std::enable_if<
    std::is_constructible<Ty1, Other1>::value &&
    std::is_constructible<Ty2, Other2>::value &&
    (!std::is_convertible<Other1, Ty1>::value ||
     !std::is_convertible<Other2, Ty2>::value), int>::type = 0>
    explicit constexpr pair(pair<Other1, Other2>&& other)
    : first(solidstl::forward<Other1>(other.first)),
    second(solidstl::forward<Other2>(other.second))
  {
  }


  // 所有赋值运算符重载均返回 *this 的引用，因此支持链式操作

  // copy assign for this pair
  // 同类型拷贝赋值
  pair& operator=(const pair& rhs)
  {
    if (this != &rhs)
    {
      first = rhs.first;
      second = rhs.second;
    }
    return *this;
  }

  // move assign for this pair
  // 同类型移动赋值
  pair& operator=(pair&& rhs) // 右值引用
  {
    if (this != &rhs)
    {
      first = solidstl::move(rhs.first);
      second = solidstl::move(rhs.second);
    }
    return *this;
  }

  // copy assign for other pair
  // 其他类型 pair 的拷贝赋值
  template <class Other1, class Other2>
  pair& operator=(const pair<Other1, Other2>& other)
  {
    first = other.first;
    second = other.second;
    return *this;
  }

  // move assign for other pair
  // 其他类型 pair 的移动赋值
  template <class Other1, class Other2>
  pair& operator=(pair<Other1, Other2>&& other)
  {
    first = solidstl::forward<Other1>(other.first);
    second = solidstl::forward<Other2>(other.second);
    return *this;
  }

  ~pair() = default; // 默认析构

  void swap(pair& other)
  {
    if (this != &other)
    {
      solidstl::swap(first, other.first);
      solidstl::swap(second, other.second);
    }
  }

};

// 重载比较操作符 
template <class Ty1, class Ty2>
bool operator==(const pair<Ty1, Ty2>& lhs, const pair<Ty1, Ty2>& rhs)
{
  return lhs.first == rhs.first && lhs.second == rhs.second;
}

template <class Ty1, class Ty2>
bool operator<(const pair<Ty1, Ty2>& lhs, const pair<Ty1, Ty2>& rhs)
{
  return lhs.first < rhs.first || (lhs.first == rhs.first && lhs.second < rhs.second);
}

template <class Ty1, class Ty2>
bool operator!=(const pair<Ty1, Ty2>& lhs, const pair<Ty1, Ty2>& rhs)
{
  return !(lhs == rhs);
}

template <class Ty1, class Ty2>
bool operator>(const pair<Ty1, Ty2>& lhs, const pair<Ty1, Ty2>& rhs)
{
  return rhs < lhs;
}

template <class Ty1, class Ty2>
bool operator<=(const pair<Ty1, Ty2>& lhs, const pair<Ty1, Ty2>& rhs)
{
  return !(rhs < lhs);
}

template <class Ty1, class Ty2>
bool operator>=(const pair<Ty1, Ty2>& lhs, const pair<Ty1, Ty2>& rhs)
{
  return !(lhs < rhs);
}

// 重载 solidstl 的 swap
template <class Ty1, class Ty2>
void swap(pair<Ty1, Ty2>& lhs, pair<Ty1, Ty2>& rhs)
{
  lhs.swap(rhs);
}

// 全局函数，让两个数据成为一个 pair
template <class Ty1, class Ty2>
pair<Ty1, Ty2> make_pair(Ty1&& first, Ty2&& second) // 万能引用
{
  return pair<Ty1, Ty2>(solidstl::forward<Ty1>(first), solidstl::forward<Ty2>(second)); // 完美转发
}

}

#endif // !MYTINYSTL_UTIL_H_

