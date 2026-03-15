// SPDX-License-Identifier: MIT
// Copyright (C) 2026 JAQUBA (https://github.com/JAQUBA)

// ============================================================================
// AppUI — Tworzenie komponentow interfejsu uzytkownika
// ============================================================================
#include "AppUI.h"
#include "AppState.h"
#include "theme.h"

#include <Core.h>
#include <UI/SimpleWindow/SimpleWindow.h>
#include <UI/Label/Label.h>
#include <UI/Button/Button.h>
#include <UI/InputField/InputField.h>
#include <UI/TextArea/TextArea.h>
#include <UI/ProgressBar/ProgressBar.h>
#include <UI/Select/Select.h>
#include <UI/CheckBox/CheckBox.h>

// ============================================================================
// Wylaczenie Visual Styles na kontrolkach (potrzebne dla dark theme)
// CheckBox i Select z visual styles ignoruja SetTextColor z WM_CTLCOLORBTN
// ============================================================================
static void disableVisualStyles(HWND hwnd) {
    static HMODULE hUxTheme = LoadLibraryW(L"uxtheme.dll");
    typedef HRESULT (WINAPI *SetWindowThemeFunc)(HWND, LPCWSTR, LPCWSTR);
    static SetWindowThemeFunc pSetWindowTheme = hUxTheme ?
        (SetWindowThemeFunc)GetProcAddress(hUxTheme, "SetWindowTheme") : nullptr;
    if (pSetWindowTheme) pSetWindowTheme(hwnd, L"", L"");
}

// ============================================================================
// Pomocnicze
// ============================================================================
static void styleBtn(SimpleWindow* win, Button* btn,
                     COLORREF bg, COLORREF text, COLORREF hover) {
    btn->setBackColor(bg);
    btn->setTextColor(text);
    btn->setHoverColor(hover);
    win->add(btn);
}

static Label* addLabel(SimpleWindow* win, int x, int y, int w, int h,
                       const wchar_t* text, COLORREF color, int fontSize = 11,
                       bool bold = false) {
    Label* lbl = new Label(x, y, w, h, text);
    win->add(lbl);
    lbl->setFont(L"Segoe UI", fontSize, bold);
    lbl->setTextColor(color);
    return lbl;
}

static Label* addStatRow(SimpleWindow* win, int x, int y, int labelW,
                          const wchar_t* caption, COLORREF valueCLR) {
    addLabel(win, x, y, labelW, 18, caption, CLR_SUBTEXT, 10);
    Label* val = addLabel(win, x + labelW, y, 120, 18, L"---", valueCLR, 10, true);
    return val;
}

// ============================================================================
// createUI
// ============================================================================
void createUI(SimpleWindow* win) {
    win->setBackgroundColor(CLR_BG);
    win->setTextColor(CLR_TEXT);

    const int m  = 16;    // margin
    const int cw = 748;   // content width (780 - 2*16)
    int y = 10;

    // --- Tytu\x0142 ---
    addLabel(win, m, y, cw, 24, L"ROBOCOPY GUI", CLR_ACCENT, 14, true);
    y += 30;

    // ==========================================================
    // SEKCJA: \x015Acie\x017Cki
    // ==========================================================
    addLabel(win, m, y, cw, 18, L"\x25B6 \x015ACIE\x017BKI", CLR_ACCENT, 11, true);
    y += 24;

    // --- \x0179r\x00F3d\x0142o ---
    addLabel(win, m, y + 4, 70, 20, L"\x0179" L"r\x00F3" L"d\x0142o:", CLR_TEXT);

    inputSource = new InputField(m + 75, y, cw - 75 - 110, 26, "",
        [](InputField*, const char*) {});
    inputSource->setPlaceholder("C:\\Users\\...");
    win->add(inputSource);

    btnBrowseSource = new Button(m + cw - 105, y, 105, 26, "Przegl\xC4\x85""daj...",
        [](Button*) {
            std::string path = browseForFolder(window->getHandle(), L"Wybierz folder \x017A" L"r\x00F3" L"d\x0142owy");
            if (!path.empty() && inputSource) {
                inputSource->setText(path.c_str());
            }
        });
    styleBtn(win, btnBrowseSource, CLR_BTN_BG, CLR_TEXT, CLR_BTN_HOVER);
    y += 34;

    // --- Cel ---
    addLabel(win, m, y + 4, 70, 20, L"Cel (baza):", CLR_TEXT);

    inputDest = new InputField(m + 75, y, cw - 75 - 110, 26, "",
        [](InputField*, const char*) {});
    inputDest->setPlaceholder("Z:\\Odzysk");
    win->add(inputDest);

    btnBrowseDest = new Button(m + cw - 105, y, 105, 26, "Przegl\xC4\x85""daj...",
        [](Button*) {
            std::string path = browseForFolder(window->getHandle(), L"Wybierz folder docelowy");
            if (!path.empty() && inputDest) {
                inputDest->setText(path.c_str());
            }
        });
    styleBtn(win, btnBrowseDest, CLR_BTN_BG, CLR_TEXT, CLR_BTN_HOVER);
    y += 42;

    // ==========================================================
    // SEKCJA: Opcje kopiowania
    // ==========================================================
    addLabel(win, m, y, cw, 18,
             L"\x25B6 OPCJE KOPIOWANIA", CLR_ACCENT, 11, true);
    y += 24;

    // --- Wiersz 1: W\x0105tki + Ponowienia ---
    addLabel(win, m, y + 4, 70, 20, L"W\x0105tki:", CLR_TEXT, 10);
    selThreads = new Select(m + 75, y, 70, 24, "2",
        [](Select*) {});
    win->add(selThreads);
    selThreads->link(&threadOptions);
    disableVisualStyles(selThreads->getHandle());

    addLabel(win, m + 165, y + 4, 80, 20, L"Ponowienia:", CLR_TEXT, 10);
    selRetry = new Select(m + 250, y, 70, 24, "0",
        [](Select*) {});
    win->add(selRetry);
    selRetry->link(&retryOptions);
    disableVisualStyles(selRetry->getHandle());

    y += 32;

    // --- Wiersz 2: CheckBoxy --- (3 na wiersz)
    int chkW = 240;
    chkCopySubdirs = new CheckBox(m, y, chkW, 22, "Kopiuj podkatalogi (/E)", true,
        [](CheckBox*, bool) {});
    win->add(chkCopySubdirs);
    disableVisualStyles(chkCopySubdirs->getHandle());

    chkRestartable = new CheckBox(m + chkW, y, chkW, 22,
        "Tryb restartowy (/ZB)", true,
        [](CheckBox*, bool) {});
    win->add(chkRestartable);
    disableVisualStyles(chkRestartable->getHandle());

    chkExcludeJunctions = new CheckBox(m + chkW * 2, y, chkW, 22, "Wyklucz junctions (/XJ)", true,
        [](CheckBox*, bool) {});
    win->add(chkExcludeJunctions);
    disableVisualStyles(chkExcludeJunctions->getHandle());
    y += 26;

    chkMirror = new CheckBox(m, y, chkW, 22, "Lustrzana kopia (/MIR)", false,
        [](CheckBox* cb, bool checked) {
            if (checked && chkCopySubdirs) {
                chkCopySubdirs->setChecked(true);
                EnableWindow(chkCopySubdirs->getHandle(), FALSE);
                if (chkPurgeExtra) {
                    chkPurgeExtra->setChecked(true);
                    EnableWindow(chkPurgeExtra->getHandle(), FALSE);
                }
            } else {
                if (chkCopySubdirs) EnableWindow(chkCopySubdirs->getHandle(), TRUE);
                if (chkPurgeExtra)  EnableWindow(chkPurgeExtra->getHandle(), TRUE);
            }
        });
    win->add(chkMirror);
    disableVisualStyles(chkMirror->getHandle());

    chkPurgeExtra = new CheckBox(m + chkW, y, chkW, 22, "Usun nadmiarowe (/PURGE)", false,
        [](CheckBox*, bool) {});
    win->add(chkPurgeExtra);
    disableVisualStyles(chkPurgeExtra->getHandle());
    y += 28;

    // --- Wiersz 3: Wylaczenie komputera ---
    chkShutdown = new CheckBox(m, y, 280, 22,
        "Wy\xC5\x82\xC4\x85""cz komputer po zako\xC5\x84""czeniu", false,
        [](CheckBox*, bool) {});
    win->add(chkShutdown);
    disableVisualStyles(chkShutdown->getHandle());

    addLabel(win, m + 290, y + 4, 55, 20, L"Timeout:", CLR_TEXT, 10);
    selShutdownTimeout = new Select(m + 350, y, 65, 24, "60",
        [](Select*) {});
    win->add(selShutdownTimeout);
    selShutdownTimeout->link(&shutdownTimeoutOptions);
    disableVisualStyles(selShutdownTimeout->getHandle());
    addLabel(win, m + 420, y + 4, 20, 20, L"s", CLR_SUBTEXT, 10);
    y += 34;

    // ==========================================================
    // SEKCJA: Kontrola
    // ==========================================================
    addLabel(win, m, y, cw, 18, L"\x25B6 KONTROLA", CLR_ACCENT, 11, true);
    y += 24;

    // --- Przyciski Start / Przerwij / Status ---
    btnStart = new Button(m, y, 160, 34, "Rozpocznij kopiowanie",
        [](Button*) { startCopy(); });
    styleBtn(win, btnStart, CLR_GREEN, CLR_BG, RGB(180, 240, 180));

    btnCancel = new Button(m + 175, y, 120, 34, "Przerwij",
        [](Button*) { cancelCopy(); });
    styleBtn(win, btnCancel, CLR_RED, CLR_BG, RGB(255, 160, 180));
    EnableWindow(btnCancel->getHandle(), FALSE);

    lblStatus = addLabel(win, m + 310, y + 8, cw - 310, 20,
                         L"Gotowy", CLR_TEAL, 11, true);
    y += 44;

    // --- ProgressBar ---
    progressBar = new ProgressBar(m, y, cw, 18);
    win->add(progressBar);
    progressBar->setColor(CLR_GREEN);
    progressBar->setBackColor(CLR_SURFACE);
    y += 26;

    // --- Aktualny plik ---
    addLabel(win, m, y, 100, 18, L"Aktualny plik:", CLR_SUBTEXT, 10);
    lblCurrentFile = addLabel(win, m + 100, y, cw - 100, 18, L"---", CLR_TEXT, 10);
    y += 24;

    // ==========================================================
    // SEKCJA: Statystyki
    // ==========================================================
    addLabel(win, m, y, cw, 18, L"\x25B6 STATYSTYKI", CLR_ACCENT, 11, true);
    y += 22;

    // Statystyki — 3 kolumny
    int col1 = m;
    int col2 = m + 250;
    int col3 = m + 500;
    int lw   = 90;

    lblFileCount  = addStatRow(win, col1, y, lw, L"Pliki:",       CLR_GREEN);
    lblDirCount   = addStatRow(win, col2, y, lw, L"Katalogi:",    CLR_GREEN);
    lblBytesCopied= addStatRow(win, col3, y, lw, L"Rozmiar:",     CLR_YELLOW);
    y += 20;

    lblSkipped    = addStatRow(win, col1, y, lw, L"Pomini\x0119te:", CLR_SUBTEXT);
    lblFailed     = addStatRow(win, col2, y, lw, L"B\x0142\x0119" L"dy:", CLR_RED);
    lblSpeed      = addStatRow(win, col3, y, lw, L"Pr\x0119" L"dko\x015B\x0107:", CLR_PEACH);
    y += 20;

    lblElapsed    = addStatRow(win, col1, y, lw, L"Czas:",        CLR_MAUVE);
    y += 30;

    // ==========================================================
    // SEKCJA: Log
    // ==========================================================
    addLabel(win, m, y, cw, 18, L"\x25B6 LOG ROBOCOPY", CLR_ACCENT, 11, true);
    y += 22;

    int logHeight = 200;
    txtLog = new TextArea(m, y, cw, logHeight);
    win->add(txtLog);
    txtLog->setFont(L"Consolas", 10, false);
    txtLog->setTextColor(CLR_TEXT);
    txtLog->setBackColor(CLR_SURFACE);
}
