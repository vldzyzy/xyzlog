#include "mmap/mmap_aux.h"
#include <cstring>
#include <defer.h>
#include <iostream>
#include "space.h"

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

    {
        xyzlog::gigabytes GB(4);
        auto MB = xyzlog::space_cast<xyzlog::megabytes>(GB);
        auto KB = xyzlog::space_cast<xyzlog::kilobytes>(MB);
        std::cout << "GB: " << GB.count() << ", MB: " << MB.count() << ", KB: " << KB.count() << std::endl;
    }
}