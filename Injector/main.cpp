#include <Windows.h>
#include <TlHelp32.h>
#include <iostream>
#include <string>

bool FileExists(const char* path) {
    DWORD attributes = GetFileAttributesA(path);
    return attributes != INVALID_FILE_ATTRIBUTES && !(attributes & FILE_ATTRIBUTE_DIRECTORY);
}

DWORD GetProcessIdByName(const wchar_t* processName) {
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);

    if (snapshot == INVALID_HANDLE_VALUE) {
        std::cout << "[-] Snapshot failed: "<< GetLastError() << "\n";
        return 0;
    }

    PROCESSENTRY32W entry = {};
    entry.dwSize = sizeof(entry);

    DWORD processId = 0;

    if (Process32FirstW(snapshot, &entry)) {
        do {
            if (_wcsicmp(entry.szExeFile, processName) == 0) {
                processId = entry.th32ProcessID;
                break;
            }

        } while (Process32NextW(snapshot, &entry));
    }

    CloseHandle(snapshot);
    return processId;
}

bool Inject(const wchar_t* processName, const char* dllPath) {
    if (!processName) {
        std::cout << "[-] Invalid input.\n";
        return 0;
    }

    if (!FileExists(dllPath)) {
        std::cout << "[-] DLL file does not exist.\n";
        return 0;
    }

    DWORD pid = GetProcessIdByName(processName);

    if (pid == 0) {
        std::cout << "[-] Process not found.\n";
        return 0;
    }

    std::cout << "[+] Process found." << std::endl;
    std::cout << "[+] PID: " << pid << std::endl;

    HANDLE hProc = OpenProcess(PROCESS_ALL_ACCESS, 1, pid);

    if (hProc == INVALID_HANDLE_VALUE) {
        std::cout << "[-] ERROR: OpenProcess\n";
        return 0;
    }

    LPVOID pDllPath = VirtualAllocEx(hProc, NULL, strlen(dllPath), (MEM_COMMIT | MEM_RESERVE), PAGE_EXECUTE_READWRITE);

    if (!pDllPath){
        std::cout << "[-] ERROR: VirtualAllocEx\n";
        return 0;
    }

    SIZE_T bytesWritten = 0;

    int lpWrite = WriteProcessMemory(hProc, pDllPath, dllPath, strlen(dllPath), &bytesWritten);

    if (!lpWrite) {
        std::cout << "[-] ERROR: WriteProcessMemory\n";
        return 0;
    }

    printf("[+] Bytes written : %d\n", bytesWritten);

    HANDLE hLoadThread = CreateRemoteThread(hProc, 0, 0,
        (LPTHREAD_START_ROUTINE)GetProcAddress(GetModuleHandleA("Kernel32.dll"),
            "LoadLibraryA"), pDllPath, 0, 0);

    if (!hLoadThread) {
        std::cout << "[-] ERROR: CreateRemoteThread\n";
        return 0;
    }

    CloseHandle(hProc);
}

int main() {
    std::wstring processName = L"TestApp.exe";
    const char* dllPath = "C:\\Users\\Hayat\\Documents\\Visual Studio 2019\\repos\\Project\\Hook\\Release\\Hook.dll";

    std::cout << "================================\n";
    std::cout << "          DLL Injector\n";
    std::cout << "================================\n\n";

    if (!Inject(processName.c_str(), dllPath)) {
        std::cout << "[+] Injection failed!\n";
    }
    else {
        std::cout << "[+] Injected!\n";
    }

    getchar();
    return 0;
}
