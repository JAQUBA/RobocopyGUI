// SPDX-License-Identifier: MIT
// Copyright (C) 2026 JAQUBA (https://github.com/JAQUBA)

// ============================================================================
// Robocopy GUI — Graficzny interfejs kopiowania na dysk sieciowy
// Bazuje na: https://github.com/JAQUBA/JQB_WindowsLib
// ============================================================================

#include <Core.h>
#include <UI/SimpleWindow/SimpleWindow.h>
#include <Util/ConfigManager.h>

#include <objbase.h>

#include "AppState.h"
#include "AppUI.h"

// ============================================================================
// setup() — Inicjalizacja aplikacji
// ============================================================================
void setup() {
    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);

    config = new ConfigManager("robocopy_gui.ini");
    isAdmin = isRunningAsAdmin();

    window = new SimpleWindow(780, 750, "Robocopy GUI", 101);
    window->init();

    window->onClose([]() {
        if (isCopying) {
            int ret = MessageBoxW(window->getHandle(),
                L"Kopiowanie w toku! Czy na pewno zamkn\x0105\x0107?",
                L"Potwierdzenie", MB_YESNO | MB_ICONWARNING);
            if (ret != IDYES) return;
            if (hRobocopyProcess) {
                TerminateProcess(hRobocopyProcess, 1);
            }
        }
        saveSettings();
    });

    createUI(window);
    loadSettings();
}

// ============================================================================
// loop() — Glowna petla (pusta — wszystko obslugiwane callbackami)
// ============================================================================
void loop() {
    static DWORD lastTick = 0;
    DWORD now = GetTickCount();
    if (now - lastTick >= 500) {
        lastTick = now;
        if (isCopying) updateElapsedTime();
        if (shutdownCountdownActive) updateShutdownCountdown();
    }
}
