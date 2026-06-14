#include <windows.h>
#include <tlhelp32.h>
#include <iostream>
#include <vector>
#include <string>

// Функция для поиска ID процесса
DWORD GetProcId(const std::string& procName) {
    DWORD procId = 0;
    HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (hSnap != INVALID_HANDLE_VALUE) {
        PROCESSENTRY32 procEntry;
        procEntry.dwSize = sizeof(procEntry);
        if (Process32First(hSnap, &procEntry)) {
            do {
                if (procName == procEntry.szExeFile) {
                    procId = procEntry.th32ProcessID;
                    break;
                }
            } while (Process32Next(hSnap, &procEntry));
        }
    }
    CloseHandle(hSnap);
    return procId;
}

// Функция для получения базового адреса модуля
uintptr_t GetModuleBaseAddress(DWORD procId, const std::string& modName) {
    uintptr_t modBaseAddr = 0;
    HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, procId);
    if (hSnap != INVALID_HANDLE_VALUE) {
        MODULEENTRY32 modEntry;
        modEntry.dwSize = sizeof(modEntry);
        if (Module32First(hSnap, &modEntry)) {
            do {
                if (modName == modEntry.szModule) {
                    modBaseAddr = (uintptr_t)modEntry.modBaseAddr;
                    break;
                }
            } while (Module32Next(hSnap, &modEntry));
        }
    }
    CloseHandle(hSnap);
    return modBaseAddr;
}

int main() {
    // === НАСТРОЙКИ ===
    const std::string processName = "ApproximatelyUp.exe"; 
    const std::string moduleName = "GameAssembly.dll";
    
    // Адрес инструкции 'sub edi, eax' (0xD41631)
    const uintptr_t offset = 0x108EDC;                  
    
    // Заменяем начало функции на 'xor eax, eax; ret' (31 C0 C3)
    std::vector<unsigned char> patch = { 0x31, 0xC0, 0xC3 }; 
    // =================

    std::cout << "[*] Searching for process: " << processName << "..." << std::endl;
    DWORD procId = GetProcId(processName);
    
    if (!procId) {
        std::cerr << "[!] ERROR: Process not found! Check the name." << std::endl;
        system("pause");
        return 1;
    }
    std::cout << "[+] Found Process ID: " << procId << std::endl;

    std::cout << "[*] Searching for module: " << moduleName << "..." << std::endl;
    uintptr_t baseAddr = GetModuleBaseAddress(procId, moduleName);
    
    if (!baseAddr) {
        std::cerr << "[!] ERROR: Could not find " << moduleName << " in process memory." << std::endl;
        system("pause");
        return 1;
    }
    std::cout << "[+] Found " << moduleName << " at: 0x" << std::hex << baseAddr << std::endl;

    uintptr_t targetAddr = baseAddr + offset;
    std::cout << "[*] Target Patch Address: 0x" << std::hex << targetAddr << std::endl;

    // Открываем процесс
    HANDLE hProcess = OpenProcess(PROCESS_ALL_ACCESS, FALSE, procId);
    if (!hProcess) {
        std::cerr << "[!] ERROR: Failed to open process. Run as Administrator!" << std::endl;
        system("pause");
        return 1;
    }

    // Меняем права доступа на запись
    DWORD oldProtect;
    std::cout << "[*] Attempting to change memory protection..." << std::endl;
    if (VirtualProtectEx(hProcess, (LPVOID)targetAddr, patch.size(), PAGE_EXECUTE_READWRITE, &oldProtect)) {
        
        // Пишем патч
        SIZE_T bytesWritten;
        if (WriteProcessMemory(hProcess, (LPVOID)targetAddr, patch.data(), patch.size(), &bytesWritten)) {
            std::cout << "[+++] SUCCESS! Memory patched. Bytes written: " << bytesWritten << std::endl;
        } else {
            std::cerr << "[!] ERROR: WriteProcessMemory failed. Code: " << GetLastError() << std::endl;
        }

        // Возвращаем права назад
        VirtualProtectEx(hProcess, (LPVOID)targetAddr, patch.size(), oldProtect, &oldProtect);
    } else {
        std::cerr << "[!] ERROR: VirtualProtectEx failed. Code: " << GetLastError() << std::endl;
    }

    CloseHandle(hProcess);
    std::cout << "\nWork finished." << std::endl;
    system("pause"); // Финальная пауза
    return 0;
}