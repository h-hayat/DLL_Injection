#include <Windows.h>
#include <iostream>

__declspec(noinline) void CheckLicense() {
	std::cout << "NOT REGISTERED!" << std::endl;
}

int main() {
	while (true) {
		CheckLicense();
		Sleep(1000);
	}
	getchar();
	return 0;
}