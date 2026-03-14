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

// ============================================================================
// createUI
// ============================================================================
void createUI(SimpleWindow* win) {
    win->setBackgroundColor(CLR_BG);

    const int m  = 16;    // margin
    const int cw = 568;   // content width (600 - 2*16)
    int y = 12;

    // --- Naglowek ---
    addLabel(win, m, y, cw, 24, L"COPY TO DRIVE Z:", CLR_ACCENT, 14, true);
    y += 32;

    // --- Separator ---
    // (linia wizualna przez etykiete)
    addLabel(win, m, y, cw, 1, L"", CLR_SURFACE2);
    y += 8;

    // --- Litera dysku zrodlowego ---
    addLabel(win, m, y + 4, 170, 20, L"Litera dysku \x017Ar\x00F3d\x0142owego:", CLR_TEXT);

    inputSource = new InputField(m + 175, y, 50, 26, "",
        [](InputField*, const char*) { updateTargetPath(); });
    inputSource->setPlaceholder("X");
    inputSource->setMaxLength(1);
    win->add(inputSource);

    addLabel(win, m + 230, y + 4, 30, 20, L":\\", CLR_SUBTEXT);
    y += 38;

    // --- Folder docelowy ---
    addLabel(win, m, y + 4, 170, 20, L"Folder docelowy:", CLR_TEXT);

    inputDest = new InputField(m + 175, y, 300, 26, "",
        [](InputField*, const char*) { updateTargetPath(); });
    inputDest->setPlaceholder("np. DyskX_backup");
    win->add(inputDest);
    y += 38;

    // --- Sciezka bazowa ---
    addLabel(win, m, y + 2, 170, 20, L"Scie\x017Cka bazowa:", CLR_SUBTEXT, 10);

    Label* lblBase = addLabel(win, m + 175, y + 2, cw - 175, 20,
                              L"\\\\HomeLab\\sda2\\Odzysk", CLR_TEXT_DIM, 10);
    y += 26;

    // --- Sciezka docelowa ---
    addLabel(win, m, y + 2, 170, 20, L"Cel:", CLR_SUBTEXT, 10);

    lblTargetPath = addLabel(win, m + 175, y + 2, cw - 175, 20,
                             L"\\\\HomeLab\\sda2\\Odzysk\\...", CLR_YELLOW, 10, true);
    y += 34;

    // --- Separator ---
    addLabel(win, m, y, cw, 1, L"", CLR_SURFACE2);
    y += 8;

    // --- Przyciski ---
    btnStart = new Button(m, y, 140, 34, "Rozpocznij kopiowanie",
        [](Button*) { startCopy(); });
    styleBtn(win, btnStart, CLR_GREEN, CLR_BG, RGB(180, 240, 180));

    btnCancel = new Button(m + 155, y, 120, 34, "Przerwij",
        [](Button*) { cancelCopy(); });
    styleBtn(win, btnCancel, CLR_RED, CLR_BG, RGB(255, 160, 180));
    EnableWindow(btnCancel->getHandle(), FALSE);

    lblStatus = addLabel(win, m + 290, y + 8, cw - 290, 20,
                         L"Gotowy", CLR_TEAL, 11, true);
    y += 44;

    // --- ProgressBar ---
    progressBar = new ProgressBar(m, y, cw, 18);
    win->add(progressBar);
    progressBar->setColor(CLR_GREEN);
    progressBar->setBackColor(CLR_SURFACE);
    y += 28;

    // --- Log wyjscia ---
    addLabel(win, m, y, cw, 18, L"Wyj\x015Bcie robocopy:", CLR_ACCENT, 10, true);
    y += 22;

    txtLog = new TextArea(m, y, cw, 300);
    win->add(txtLog);
    txtLog->setFont(L"Consolas", 10, false);
    txtLog->setTextColor(CLR_TEXT);
    txtLog->setBackColor(CLR_SURFACE);
}
