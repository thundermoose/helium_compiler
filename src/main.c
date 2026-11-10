#include <stdio.h>
#include <stdlib.h>
#include <test/test.h>

int main() {
#ifndef NDEBUG
        printf("Debug build\n");
#endif
#ifndef NTEST
        printf("Test build\n");
#endif
        printf("Dummy main\n");
}
