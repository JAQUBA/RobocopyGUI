// ============================================================================
// Robocopy GUI — Graficzny interfejs kopiowania na dysk sieciowy
// Bazuje na: https://github.com/JAQUBA/JQB_WindowsLib
// ============================================================================

#include <Core.h>
#include <UI/SimpleWindow/SimpleWindow.h>

#include "AppState.h"
#include "AppUI.h"

// ============================================================================
// setup() — Inicjalizacja aplikacji
// ============================================================================
void setup() {
    window = new SimpleWindow(600, 580, "Robocopy GUI - Copy to HomeLab", 101);
    window->init();

    window->onClose([]() {
        if (isCopying) {
            int ret = MessageBoxW(window->getHandle(),
                L"Kopiowanie w toku! Czy na pewno zamkn\x0105\x0107?",
                L"Potwierdzenie", MB_YESNO | MB_ICONWARNING);
            if (ret != IDYES) return;
            if (procInfo.hProcess) {
                TerminateProcess(procInfo.hProcess, 1);
            }
        }
    });

    createUI(window);
}

// ============================================================================
// loop() — Glowna petla (pusta — wszystko obslugiwane callbackami)
// ============================================================================
void loop() {}
