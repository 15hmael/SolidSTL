#include "iterator.h"

int main() {
    solidstl::pair<int, double> p;
    bool is_p = solidstl::is_pair<decltype(p)>::value; // is_p为true
    bool is_not_p = solidstl::is_pair<int>::value;     // is_not_p为false
}