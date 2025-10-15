#ifndef SOLIDSTL_ITERATOR_H_
#define SOLIDSTL_ITERATOR_H_

// 引入标准库的<cstddef>，提供ptrdiff_t等类型
#include <cstddef>

#include "type_traits.h"

namespace solidstl
{

/*
    五种迭代器类型
    - 迭代器标签是“空结构体”，仅用于标识迭代器的类型（分类）。
    - 继承关系体现了迭代器的能力层级：随机访问迭代器具备双向迭代器的全部能力，以此类推。
    - 作用：在编译时通过标签区分迭代器类型，实现函数重载（如后续的 `distance` 和 `advance`）。
*/
struct input_iterator_tag {};
struct output_iterator_tag {};
struct forward_iterator_tag : public input_iterator_tag {};
struct bidirectional_iterator_tag : public forward_iterator_tag {}; // 双向迭代器
struct random_access_iterator_tag : public bidirectional_iterator_tag {}; // 随机访问迭代器

/*
    iterator 模板
    - 为自定义迭代器提供的模板基类，封装了迭代器的5个“关联类型”（必须实现的类型接口）。
    - 用户定义迭代器时，可继承该模板并指定参数，避免手动定义关联类型。
*/
template <class Category, class T, class Distance = ptrdiff_t,
  class Pointer = T*, class Reference = T&>
  struct iterator
{
  typedef Category                             iterator_category; // 迭代器类型（标签）
  typedef T                                    value_type; // 迭代器指向的元素类型
  typedef Pointer                              pointer; // 元素的指针类型
  typedef Reference                            reference; // 元素的引用类型
  typedef Distance                             difference_type; // 两个迭代器之间的距离类型
};

// iterator traits 迭代器特性萃取
// 迭代器特性萃取用于“提取”任意迭代器的关联类型（如 `value_type`、`iterator_category` 等），是 STL 中“算法与容器分离”的核心机制。
template <class T>
struct has_iterator_cat
{
private:
  struct two { char a; char b; }; // 大小为2的结构体
  // 重载test函数：若T没有iterator_category，匹配此版本，返回two
  template <class U> static two test(...);
  // 若T有iterator_category，匹配此版本，返回char（大小为1）
  template <class U> static char test(typename U::iterator_category* = 0);
public:
  // 通过test函数返回值的大小判断T是否有iterator_category
  static const bool value = sizeof(test<T>(0)) == sizeof(char);
};

template <class Iterator, bool>
struct iterator_traits_impl {};

template <class Iterator>
struct iterator_traits_impl<Iterator, true>
{
  typedef typename Iterator::iterator_category iterator_category;
  typedef typename Iterator::value_type        value_type;
  typedef typename Iterator::pointer           pointer;
  typedef typename Iterator::reference         reference;
  typedef typename Iterator::difference_type   difference_type;
};

template <class Iterator, bool>
struct iterator_traits_helper {};

template <class Iterator>
struct iterator_traits_helper<Iterator, true>
  : public iterator_traits_impl<Iterator,
  std::is_convertible<typename Iterator::iterator_category, input_iterator_tag>::value ||
  std::is_convertible<typename Iterator::iterator_category, output_iterator_tag>::value>
{
};

// 萃取迭代器的特性
template <class Iterator>
struct iterator_traits 
  : public iterator_traits_helper<Iterator, has_iterator_cat<Iterator>::value> {};

// 针对原生指针的偏特化版本,针对原生指针（如 int*、double*）
// 原生指针（如 int*）不是类类型，没有 iterator_category 等内部类型，
// 但在 STL 中，指针可以被当作 “随机访问迭代器” 使用（比如 vector 的迭代器本质就是指针）。
// 偏特化版本的作用是：手动为指针 “补充” 迭代器的 5 个关联类型，
// 让指针能像普通迭代器一样被算法（如 sort、distance）处理。
template <class T>
struct iterator_traits<T*>
{
  typedef random_access_iterator_tag           iterator_category;
  typedef T                                    value_type;
  typedef T*                                   pointer;
  typedef T&                                   reference;
  typedef ptrdiff_t                            difference_type;
};

template <class T>
struct iterator_traits<const T*>
{
  typedef random_access_iterator_tag           iterator_category;
  typedef T                                    value_type;
  typedef const T*                             pointer;
  typedef const T&                             reference;
  typedef ptrdiff_t                            difference_type;
};

// 判断迭代器 T 的类型标签（iterator_category）是否能转换为目标标签 U（即 T 是否属于 U 代表的迭代器类型，或其子类型），
// 通用版本（bool = has_iterator_cat<iterator_traits<T>>::value），
// 若 T 的 iterator_category 能转 U，则 m_bool_constant 的值为 true（T 属于 U 类迭代器），否则为 false。
template <class T, class U, bool = has_iterator_cat<iterator_traits<T>>::value>
struct has_iterator_cat_of
  : public m_bool_constant<std::is_convertible< 
  typename iterator_traits<T>::iterator_category, U>::value>
  // std::integral_constant是一个基础模板类，它接受一个整型类型T和该类型的值v，并定义了一个静态常量value，其值为v。
  // m_bool_constant就是基于std::integral_constant定义的，它将T固定为bool类型。
  // m_bool_constant可以用来方便地表示布尔常量，并且可以在编译期进行类型判断和选择。
{
};

// 判断迭代器 T 的类型标签（iterator_category）是否能转换为目标标签 U（即 T 是否属于 U 代表的迭代器类型，或其子类型），
// 偏特化版本（bool = false），T 是非法迭代器，无法萃取到 iterator_category，直接继承 m_false_type（值为 false）
template <class T, class U>
struct has_iterator_cat_of<T, U, false> : public m_false_type {};

// 基于 has_iterator_cat_of，代码封装了 6 个更直观的检测模板，无需手动传入目标标签，直接判断迭代器类型：

// 严格的输入迭代器，只匹配 “纯输入迭代器”（如 istream_iterator），排除功能更强的前向 / 双向 / 随机访问迭代器。
template <class Iter>
struct is_exactly_input_iterator : public m_bool_constant<has_iterator_cat_of<Iter, input_iterator_tag>::value && 
    !has_iterator_cat_of<Iter, forward_iterator_tag>::value> {};

// 只要迭代器具备 “输入能力”（能读元素），就返回 true。
template <class Iter>
struct is_input_iterator : public has_iterator_cat_of<Iter, input_iterator_tag> {};

// 匹配具备 “输出能力”（能写元素）的迭代器。
template <class Iter>
struct is_output_iterator : public has_iterator_cat_of<Iter, output_iterator_tag> {};

// 匹配具备 “正向重复遍历” 能力的迭代器（如 forward_list::iterator）。
template <class Iter>
struct is_forward_iterator : public has_iterator_cat_of<Iter, forward_iterator_tag> {};

// 匹配具备 “双向遍历” 能力的迭代器（如 list::iterator、map::iterator）
template <class Iter>
struct is_bidirectional_iterator : public has_iterator_cat_of<Iter, bidirectional_iterator_tag> {};

// 匹配具备 “随机访问” 能力的迭代器（如 vector::iterator、array::iterator、原生指针 int*）。
template <class Iter>
struct is_random_access_iterator : public has_iterator_cat_of<Iter, random_access_iterator_tag> {};

// 是否为合法迭代器
template <class Iterator>
struct is_iterator :
  public m_bool_constant<is_input_iterator<Iterator>::value ||
    is_output_iterator<Iterator>::value>
{
};

// 萃取某个迭代器的 category
template <class Iterator>
typename iterator_traits<Iterator>::iterator_category // 返回值类型：typename iterator_traits<Iterator>::iterator_category
// iterator_traits<Iterator>：通过迭代器特性萃取器，获取 Iterator 的特性结构体（包含 iterator_category、value_type 等）。
// ::iterator_category：从特性结构体中提取 iterator_category 成员（即迭代器的类型标签，如 random_access_iterator_tag）。
// typename：必须添加的关键字。因为 iterator_traits<Iterator>::iterator_category 是依赖于模板参数的类型（编译器无法确定它是类型还是成员变量），typename 明确告诉编译器：这是一个类型。
iterator_category(const Iterator&) // 函数接收一个迭代器的 const 引用（const Iterator&），但没有使用这个参数的值（参数名被省略，因为只需通过类型推导获取 Iterator 类型）。
{
  typedef typename iterator_traits<Iterator>::iterator_category Category; // 用 typedef 为迭代器标签类型取一个别名 Category（简化代码）。
  return Category(); // 返回 Category 类型的默认构造实例（如 return random_access_iterator_tag();）。
  // 由于迭代器标签是 “空结构体”（如 struct input_iterator_tag {};），它的默认实例不包含任何数据，仅用于在编译期标识迭代器类型。
}

// 萃取某个迭代器的 distance_type
template <class Iterator>
typename iterator_traits<Iterator>::difference_type* 
distance_type(const Iterator&)
{
  return static_cast<typename iterator_traits<Iterator>::difference_type*>(0);
}

// 萃取某个迭代器的 value_type
template <class Iterator>
typename iterator_traits<Iterator>::value_type*
value_type(const Iterator&)
{
  return static_cast<typename iterator_traits<Iterator>::value_type*>(0);
}

// 以下函数用于计算迭代器间的距离

// distance 的 input_iterator_tag 的版本
template <class InputIterator>
typename iterator_traits<InputIterator>::difference_type
distance_dispatch(InputIterator first, InputIterator last, input_iterator_tag)
{
  typename iterator_traits<InputIterator>::difference_type n = 0;
  while (first != last)
  {
    ++first;
    ++n;
  }
  return n;
}

// distance 的 random_access_iterator_tag 的版本
template <class RandomIter>
typename iterator_traits<RandomIter>::difference_type
distance_dispatch(RandomIter first, RandomIter last,
                  random_access_iterator_tag)
{
  return last - first;
}

template <class InputIterator>
typename iterator_traits<InputIterator>::difference_type
distance(InputIterator first, InputIterator last)
{
  return distance_dispatch(first, last, iterator_category(first));
}

// 以下函数用于让迭代器前进 n 个距离

// advance 的 input_iterator_tag 的版本
template <class InputIterator, class Distance>
void advance_dispatch(InputIterator& i, Distance n, input_iterator_tag)
{
  while (n--) 
    ++i;
}

// advance 的 bidirectional_iterator_tag 的版本
template <class BidirectionalIterator, class Distance>
void advance_dispatch(BidirectionalIterator& i, Distance n, bidirectional_iterator_tag)
{
  if (n >= 0)
    while (n--)  ++i;
  else
    while (n++)  --i;
}

// advance 的 random_access_iterator_tag 的版本
template <class RandomIter, class Distance>
void advance_dispatch(RandomIter& i, Distance n, random_access_iterator_tag)
{
  i += n;
}

template <class InputIterator, class Distance>
void advance(InputIterator& i, Distance n)
{
  advance_dispatch(i, n, iterator_category(i));
}

/*****************************************************************************************/

// 模板类 : reverse_iterator
// 代表反向迭代器，使前进为后退，后退为前进
template <class Iterator>
class reverse_iterator
{
private:
  Iterator current;  // 记录对应的正向迭代器

public:
  // 反向迭代器的五种相应型别
  typedef typename iterator_traits<Iterator>::iterator_category iterator_category;
  typedef typename iterator_traits<Iterator>::value_type        value_type;
  typedef typename iterator_traits<Iterator>::difference_type   difference_type;
  typedef typename iterator_traits<Iterator>::pointer           pointer;
  typedef typename iterator_traits<Iterator>::reference         reference;

  typedef Iterator                                              iterator_type;
  typedef reverse_iterator<Iterator>                            self;

public:
  // 构造函数
  reverse_iterator() {}
  explicit reverse_iterator(iterator_type i) :current(i) {}
  reverse_iterator(const self& rhs) :current(rhs.current) {}

public:
  // 取出对应的正向迭代器
  iterator_type base() const 
  { return current; }

  // 重载操作符
  reference operator*() const
  { // 实际对应正向迭代器的前一个位置
    auto tmp = current;
    return *--tmp;
  }
  pointer operator->() const
  {
    return &(operator*());
  }

  // 前进(++)变为后退(--)
  self& operator++()
  {
    --current;
    return *this;
  }
  self operator++(int)
  {
    self tmp = *this;
    --current;
    return tmp;
  }
  // 后退(--)变为前进(++)
  self& operator--()
  {
    ++current;
    return *this;
  }
  self operator--(int)
  {
    self tmp = *this;
    ++current;
    return tmp;
  }

  self& operator+=(difference_type n)
  {
    current -= n;
    return *this;
  }
  self operator+(difference_type n) const
  {
    return self(current - n);
  }
  self& operator-=(difference_type n)
  {
    current += n;
    return *this;
  }
  self operator-(difference_type n) const
  {
    return self(current + n);
  }

  reference operator[](difference_type n) const
  {
    return *(*this + n);
  }
};

// 重载 operator-
template <class Iterator>
typename reverse_iterator<Iterator>::difference_type
operator-(const reverse_iterator<Iterator>& lhs,
          const reverse_iterator<Iterator>& rhs)
{
  return rhs.base() - lhs.base();
}

// 重载比较操作符
template <class Iterator>
bool operator==(const reverse_iterator<Iterator>& lhs,
                const reverse_iterator<Iterator>& rhs)
{
  return lhs.base() == rhs.base();
}

template <class Iterator>
bool operator<(const reverse_iterator<Iterator>& lhs,
  const reverse_iterator<Iterator>& rhs)
{
  return rhs.base() < lhs.base();
}

template <class Iterator>
bool operator!=(const reverse_iterator<Iterator>& lhs,
                const reverse_iterator<Iterator>& rhs)
{
  return !(lhs == rhs);
}

template <class Iterator>
bool operator>(const reverse_iterator<Iterator>& lhs,
               const reverse_iterator<Iterator>& rhs)
{
  return rhs < lhs;
}

template <class Iterator>
bool operator<=(const reverse_iterator<Iterator>& lhs,
                const reverse_iterator<Iterator>& rhs)
{
  return !(rhs < lhs);
}

template <class Iterator>
bool operator>=(const reverse_iterator<Iterator>& lhs,
                const reverse_iterator<Iterator>& rhs)
{
  return !(lhs < rhs);
}

} // namespace solidstl

#endif // !SOLIDSTL_ITERATOR_H_