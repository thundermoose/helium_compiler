#include <stdlib.h>
#include <stdio.h>

int main() {
	#ifndef NDEBUG
	printf("Debug build\n");
	#endif
	#ifndef NTEST
	printf("Test build\n");
	#endif
	printf("Dummy main\n");
}
