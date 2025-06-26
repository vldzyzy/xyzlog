#include "mmap/mmap_aux.h"
#include <cstring>
#include <defer.h>
#include <iostream>

void add(int a, int b) {
    std::cout << a + b << std::endl;
}

int main() {
    {
        DEFER {add(1, 2);};
        std::cout << "defer add = ";
    }

    {
        DEFER {
            std::cout << "Hello World!" << std::endl;
        };
    }
}
