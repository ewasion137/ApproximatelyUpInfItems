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
    // Настройки — замени имя EXE на реальное
    const std::string processName = "Game.exe"; 
    const std::string moduleName = "GameAssembly.dll";
    const uintptr_t offset = 0xD41780;
    
    // Инструкция mov [rsi+74], eax (89 46 74) меняем на NOP NOP NOP (90 90 90)
    std::vector<unsigned char> patch = { 0x90, 0x90, 0x90 };

    std::cout << "Searching for process..." << std::endl;
    DWORD procId = GetProcId(processName);
    if (!procId) {
        std::cerr << "Process not found! Make sure the game is running." << std::endl;
        return 1;
    }

    uintptr_t baseAddr = GetModuleBaseAddress(procId, moduleName);
    if (!baseAddr) {
        std::cerr << "Module " << moduleName << " not found!" << std::endl;
        return 1;
    }

    uintptr_t targetAddr = baseAddr + offset;
    std::cout << "Target Address: 0x" << std::hex << targetAddr << std::endl;

    HANDLE hProcess = OpenProcess(PROCESS_ALL_ACCESS, FALSE, procId);
    if (!hProcess) {
        std::cerr << "Failed to open process! Try running as Administrator." << std::endl;
        return 1;
    }

    // Снимаем защиту памяти (разрешаем запись в область кода)
    DWORD oldProtect;
    if (VirtualProtectEx(hProcess, (LPVOID)targetAddr, patch.size(), PAGE_EXECUTE_READWRITE, &oldProtect)) {
        
        // Записываем патч
        SIZE_T bytesWritten;
        if (WriteProcessMemory(hProcess, (LPVOID)targetAddr, patch.data(), patch.size(), &bytesWritten)) {
            std::cout << "Successfully patched! Infinite items active." << std::endl;
        } else {
            std::cerr << "WriteProcessMemory failed. Error: " << GetLastError() << std::endl;
        }

        // Возвращаем защиту обратно
        VirtualProtectEx(hProcess, (LPVOID)targetAddr, patch.size(), oldProtect, &oldProtect);
    } else {
        std::cerr << "VirtualProtectEx failed. Error: " << GetLastError() << std::endl;
    }

    CloseHandle(hProcess);
    system("pause");
    return 0;
}