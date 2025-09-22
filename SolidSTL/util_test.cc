#include "util.h"
#include <iostream>

struct A {
    int a;
    A(){}
    A(const A& other) {
        a = other.a;
        std::cout << "拷贝构造" << std::endl;
    }

    A(double x){

    }
};

struct B {
    int b;
    double c;
    B () {
        b = 1;
    }

    explicit B(const B& other) {
        b = other.b;
        std::cout << "explicit 拷贝构造" << std::endl;
    }

    // explicit 转换构造函数（int→B 需显式）
    explicit B(int x) : c(x) {

    }
};

int main() {
    solidstl::pair<int, double> p(1, 3.14);
    bool is_p = solidstl::is_pair<decltype(p)>::value; // is_p为true
    bool is_not_p = solidstl::is_pair<int>::value;     // is_not_p为false

    std::cout << "is_p " << is_p << ", is not p " << is_not_p << std::endl;

    // default constructiable
    solidstl::pair<A, B> con1{};
    auto con2 = solidstl::pair<A, B>();

    // implicit constructiable for this type
    const A& a1 = A();
    solidstl::pair<A, A> con3(a1, a1);

    const A a;
    solidstl::pair<A, A> con4(a, a1);

    // A a = A();
    // solidstl::pair<A, A> con(a, a);
    /*
    这个调用implicit constructiable for this type失败了，调用的是implicit constructiable for other type，分析一下：
    
    首先，A 的定义中，有显式拷贝构造函数（A(const A& other)），
    因此 std::is_copy_constructible<A>::value 为 true（满足可拷贝构造条件）。

    const A& 到 A 的转换：由于拷贝构造函数是非 explicit 的，
    std::is_convertible<const A&, A>::value 为 true（满足隐式转换条件）。

    核心在于 C++ 重载决议的匹配优先级——a 是非常量左值，
    而泛化构造函数的 Other1&&（万能引用）对非常量左值的匹配度，高于 const Ty1& 版本。
    */

    // explicit constructible for this type
    const B b;
    solidstl::pair<A, B> con5(a, b);

    // 默认拷贝构造函数
    auto con6(con5);

    // 默认移动构造函数
    auto con7(std::move(con5));

    // implicit constructiable for other type
    solidstl::pair<int, long> con8(2.22, 6.77);

    // explicit constructiable for other pair
    // B bb = (B)1;
    solidstl::pair<B,B> con9(3,3);

    // implicit constructiable for other pair
    solidstl::pair<A, A> con10(solidstl::make_pair(1,1));

    // explicit constructiable for other pair
    solidstl::pair<B, B> con11(solidstl::make_pair(1,1));
}