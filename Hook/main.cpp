#include <Windows.h>
#include <iostream>

void Licensed() {
	printf("HOOKED & REGISTERED!\n");
}

void EnableFunctionHook() {
    printf("[+] HookAddress: 0x%X\n", *Licensed);

    DWORD funcAddress = (DWORD)GetModuleHandleA(NULL) + 0x1000; //Base + RVA (because of ASLR)

    const DWORD instructionSize = 5;
    DWORD relativeAddress = (DWORD)Licensed - (funcAddress + instructionSize);

    printf("[+] RelativeAddress : 0x%X\n", relativeAddress);

    DWORD oldProtect;

    if (!VirtualProtect((LPVOID)funcAddress, instructionSize, PAGE_EXECUTE_READWRITE, &oldProtect)) {
        printf("[-] ERROR: VirtualProtect\n");
        return;
    }

    BYTE jmp[5] = { 0xE9 };
    memcpy(jmp + 1, &relativeAddress, sizeof(relativeAddress));
    memcpy((void*)funcAddress, jmp, instructionSize);

    VirtualProtect((LPVOID)funcAddress, instructionSize, oldProtect, &oldProtect);

    printf("[+] JMP written at 0x%X\n\n", (DWORD)funcAddress);
}

void initHook() {
    printf("\n\n[+] Thread started...");
    EnableFunctionHook();
}

bool WINAPI DllMain(HINSTANCE hinstDLL, DWORD dwReason, LPVOID lpReserved) {
	if (dwReason == DLL_PROCESS_ATTACH) {
        CreateThread(nullptr, 0, reinterpret_cast<LPTHREAD_START_ROUTINE>(initHook), nullptr, 0, nullptr);
	}
	return true;
}