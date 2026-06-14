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
    
    // !!! ВСТАВЬ СЮДА ОФФСЕТ (RVA), КОТОРЫЙ НАЙДЕШЬ В dnSpy !!!
    const uintptr_t offset = 0x17F294;                  
    
    // Ассемблерный патч:
    // mov eax, 0x000F423F  (999999 в десятичной системе) -> B8 3F 42 0F 00
    // ret                                                -> C3
    std::vector<unsigned char> patch = { 0xB8, 0x3F, 0x42, 0x0F, 0x00, 0xC3 }; 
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
            std::cout << "[+++] SUCCESS! Functions patched. Items set to 999999!" << std::endl;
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
    system("pause");
    return 0;
}