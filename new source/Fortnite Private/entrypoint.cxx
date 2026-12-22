#include "driver/driver.hpp"
#include "settings/settings.h"
#include "overlay/overlay.h"
#include "sdk/offsets.h"
#include "src/aimbot/aimbot.h"
#include "overlay/config.h"
#include <iostream>
#include <thread>
#include <chrono>
#include <windows.h>
#include <string>
#include <thread>
#include <chrono>
#include <ctime>
#include <filesystem>
#include <iostream>
#include <limits>
#include <random>
#undef max

std::string GenerateRandomTitle(size_t length)
{
    const char characters[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";
    std::random_device rd;
    std::mt19937 generator(rd());
    std::uniform_int_distribution<> distribution(0, sizeof(characters) - 2);

    std::string randomString;
    randomString.reserve(length);
    for (size_t i = 0; i < length; ++i) {
        randomString += characters[distribution(generator)];
    }
    return randomString;
}

void StartTitleRandomizerThread()
{
    std::thread([]() {
        while (true) {
            std::string randomizedTitle = "blehh - " + GenerateRandomTitle(8) + " - FORTNITE";
            SetConsoleTitleA(randomizedTitle.c_str());
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
        }).detach();
}

int main() 
{
    cfg::load_all();
    std::thread(cfg::save_loop).detach();
    StartTitleRandomizerThread();

    globals.ScreenX = GetSystemMetrics(SM_CXSCREEN);
    globals.ScreenY = GetSystemMetrics(SM_CYSCREEN);

    globals.ScreenXHALF = globals.ScreenX / 2;
    globals.ScreenYHALF = globals.ScreenY / 2;

  
    if (!mem::get_driver())
    {
        std::cout << "[-] failed to open driver device\n";
        std::cout << "    map nik.sys with kdmapper (admin), then relaunch.\n";
        DriverKernel::PrintDiagnostics();
        Sleep(3000);
        return 1;
    }

    bool Fortnite = false;
    while (!Fortnite)
    {
        if (mem::get_process(L"FortniteClient-Win64-Shipping.exe"))
        {
            Fortnite = true;
        }
        else
        {
            std::cout << "[*] Open Fortnite...\n";
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
    }

    if (!mem::CR3()) {
        std::cout << "[-] Failed to bypass eac PML4 modules" << std::endl;
        Sleep(1500);
        return 1;
    }

    gamebase = mem::find_base_address();
    if (!gamebase) {
        
        std::cout << "[-] Failed to get fortnite's base address" << std::endl;
		Sleep(1500);
        return 1;
    }

    // Chain health check: stale offsets show up here as zeros before the menu opens.
    {
        const uintptr_t engine = mem::Read1<uintptr_t>(gamebase + offsets::Gengine);
        const uintptr_t viewport = engine ? mem::Read1<uintptr_t>(engine + offsets::GameViewport) : 0;
        const uintptr_t world = GetWorldFromGEngine();
        const uintptr_t game_state = world ? mem::Read1<uintptr_t>(world + offsets::GameState) : 0;
        const uintptr_t players = game_state ? mem::Read1<uintptr_t>(game_state + offsets::PlayerArray) : 0;
        const int player_count = game_state ? mem::Read1<int>(game_state + offsets::PlayerArray + sizeof(uintptr_t)) : 0;
        std::cout << "[*] GEngine=0x" << std::hex << engine
                  << " Viewport=0x" << viewport
                  << " World=0x" << world
                  << " GameState=0x" << game_state
                  << " Players=0x" << players << std::dec
                  << " (" << player_count << ")\n";
    }

    MessageBoxA(
        NULL,
        "Make sure the Discord In-Game Overlay is ENABLED.\n\n"
        "Launch Fortnite and wait until you are in the lobby.\n\n"
        "Press OK once you are ready.",
        "blehh - INFO",
        MB_OK | MB_ICONINFORMATION
    );

    std::thread(aimbot::thread).detach();

    overlay::start();

    cfg::save_all();
    return 0;
}