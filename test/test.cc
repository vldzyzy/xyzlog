#include "internal_log.h"

int main() {
    LOG_INFO("hello, world");
    LOG_DEBUG("1 + 2 =  {}", 3);
    LOG_ERROR("{} + {} = {}", 111, 222, 333);
}