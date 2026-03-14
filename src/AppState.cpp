// ============================================================================
// AppState — Implementacja stanu globalnego
// ============================================================================
#include "AppState.h"
#include "theme.h"

#include <Core.h>
#include <UI/SimpleWindow/SimpleWindow.h>
#include <UI/Label/Label.h>
#include <UI/InputField/InputField.h>
#include <UI/TextArea/TextArea.h>
#include <UI/Button/Button.h>
#include <UI/ProgressBar/ProgressBar.h>
#include <Util/StringUtils.h>

#include <cstdio>
#include <ctime>

// ============================================================================
// Definicje zmiennych globalnych
// ============================================================================
SimpleWindow*   window          = nullptr;
InputField*     inputSource     = nullptr;
InputField*     inputDest       = nullptr;
Label*          lblTargetPath   = nullptr;
Label*          lblStatus       = nullptr;
TextArea*       txtLog          = nullptr;
Button*         btnStart        = nullptr;
Button*         btnCancel       = nullptr;
ProgressBar*    progressBar     = nullptr;

bool            isCopying       = false;
HANDLE          hCopyThread     = NULL;
HANDLE          hReadPipeOut    = NULL;
PROCESS_INFORMATION procInfo    = {};

std::string     basePath        = "\\\\HomeLab\\sda2\\Odzysk";

// ============================================================================
// Aktualizacja wyswietlanej sciezki docelowej
// ============================================================================
void updateTargetPath() {
    if (!inputDest || !lblTargetPath) return;
    std::string dest = inputDest->getText();
    std::string path = basePath + "\\" + dest;
    std::wstring wpath = StringUtils::utf8ToWide(path);
    lblTargetPath->setText(wpath.c_str());
}

// ============================================================================
// Logowanie do TextArea
// ============================================================================
void logMsg(const wchar_t* msg) {
    if (txtLog) {
        txtLog->append(std::wstring(msg) + L"\r\n");
    }
}

void logMsg(const std::wstring& msg) {
    logMsg(msg.c_str());
}

// ============================================================================
// Watek odczytu wyjscia robocopy
// ============================================================================
static DWORD WINAPI ReadPipeThread(LPVOID) {
    char buffer[4096];
    DWORD bytesRead;

    while (ReadFile(hReadPipeOut, buffer, sizeof(buffer) - 1, &bytesRead, NULL) && bytesRead > 0) {
        buffer[bytesRead] = '\0';
        std::wstring wline = StringUtils::utf8ToWide(std::string(buffer, bytesRead));
        // Wyslij do glownego watku UI przez PostMessage
        wchar_t* copy = new wchar_t[wline.size() + 1];
        wcscpy(copy, wline.c_str());
        PostMessageW(window->getHandle(), WM_APP + 200, (WPARAM)copy, 0);
    }

    // Poczekaj na zakonczenie procesu
    WaitForSingleObject(procInfo.hProcess, INFINITE);

    DWORD exitCode = 0;
    GetExitCodeProcess(procInfo.hProcess, &exitCode);
    CloseHandle(procInfo.hProcess);
    CloseHandle(procInfo.hThread);
    CloseHandle(hReadPipeOut);
    hReadPipeOut = NULL;
    procInfo = {};

    // Powiadom UI o zakonczeniu
    PostMessageW(window->getHandle(), WM_APP + 201, (WPARAM)exitCode, 0);
    return 0;
}

// ============================================================================
// Hook WindowProc — obsluga komunikatow z watku
// ============================================================================
static LRESULT CALLBACK CopySubclassProc(HWND hwnd, UINT msg, WPARAM wParam,
                                          LPARAM lParam, UINT_PTR, DWORD_PTR) {
    if (msg == WM_APP + 200) {
        // Tekst z robocopy
        wchar_t* text = (wchar_t*)wParam;
        if (text) {
            if (txtLog) txtLog->append(std::wstring(text));
            delete[] text;
        }
        return 0;
    }
    if (msg == WM_APP + 201) {
        // Robocopy zakonczony
        DWORD exitCode = (DWORD)wParam;
        isCopying = false;
        if (btnStart)  EnableWindow(btnStart->getHandle(), TRUE);
        if (btnCancel) EnableWindow(btnCancel->getHandle(), FALSE);
        if (progressBar) {
            progressBar->setMarquee(false);
            progressBar->setProgress(100);
        }

        wchar_t buf[128];
        _snwprintf(buf, 127, L"\r\n====== KOPIOWANIE ZAKO\x0143CZONE (kod: %lu) ======\r\n", exitCode);
        buf[127] = 0;
        logMsg(buf);

        if (exitCode <= 3) {
            if (lblStatus) lblStatus->setText(L"Zako\x0144czono pomy\x015Blnie");
        } else {
            if (lblStatus) lblStatus->setText(L"Zako\x0144czono z b\x0142\x0119dami");
        }
        return 0;
    }
    return DefSubclassProc(hwnd, msg, wParam, lParam);
}

// ============================================================================
// Instalacja subclass proc (wolana raz po init okna)
// ============================================================================
static bool subclassInstalled = false;

static void ensureSubclass() {
    if (subclassInstalled || !window) return;
    SetWindowSubclass(window->getHandle(), CopySubclassProc, 1, 0);
    subclassInstalled = true;
}

// ============================================================================
// Rozpoczecie kopiowania
// ============================================================================
void startCopy() {
    if (isCopying) return;
    if (!inputSource || !inputDest) return;

    std::string source = inputSource->getText();
    std::string dest   = inputDest->getText();

    if (source.empty()) {
        MessageBoxW(window->getHandle(),
            L"Podaj liter\x0119 dysku \x017A\x0072\x00F3d\x0142owego!", L"B\x0142\x0105d", MB_ICONWARNING);
        return;
    }
    if (dest.empty()) {
        MessageBoxW(window->getHandle(),
            L"Podaj nazw\x0119 folderu docelowego!", L"B\x0142\x0105d", MB_ICONWARNING);
        return;
    }

    // Walidacja — litera dysku (1 znak A-Z)
    if (source.length() > 2 || !isalpha((unsigned char)source[0])) {
        MessageBoxW(window->getHandle(),
            L"Litera dysku musi by\x0107 pojedyncz\x0105 liter\x0105 (np. X)!",
            L"B\x0142\x0105d", MB_ICONWARNING);
        return;
    }
    char driveLetter = (char)toupper((unsigned char)source[0]);

    ensureSubclass();

    // Stworz sciezke docelowa
    std::string targetPath = basePath + "\\" + dest;

    // Stworz foldery
    CreateDirectoryA(basePath.c_str(), NULL);
    CreateDirectoryA(targetPath.c_str(), NULL);

    // Data na potrzeby loga
    time_t now = time(NULL);
    struct tm tmNow;
    localtime_s(&tmNow, &now);
    char datestamp[32];
    _snprintf(datestamp, 31, "%04d-%02d-%02d",
              tmNow.tm_year + 1900, tmNow.tm_mon + 1, tmNow.tm_mday);
    datestamp[31] = 0;

    // Sciezka do pliku logu
    char logPath[512];
    _snprintf(logPath, 511, "%s-%s.log", dest.c_str(), datestamp);
    logPath[511] = 0;

    // Zbuduj komende robocopy
    char cmdLine[2048];
    _snprintf(cmdLine, 2047,
        "robocopy %c:\\ \"%s\" *.* /ZB /E /XJ /R:0 /W:0 /MT:2 /TEE /A-:RSH /LOG+:\"%s\" /NP /BYTES",
        driveLetter, targetPath.c_str(), logPath);
    cmdLine[2047] = 0;

    // Stworz pipe do odczytu stdout
    SECURITY_ATTRIBUTES sa = {};
    sa.nLength = sizeof(sa);
    sa.bInheritHandle = TRUE;

    HANDLE hWritePipe = NULL;
    if (!CreatePipe(&hReadPipeOut, &hWritePipe, &sa, 0)) {
        logMsg(L"Blad tworzenia pipe!");
        return;
    }
    SetHandleInformation(hReadPipeOut, HANDLE_FLAG_INHERIT, 0);

    STARTUPINFOA si = {};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
    si.hStdOutput = hWritePipe;
    si.hStdError  = hWritePipe;
    si.wShowWindow = SW_HIDE;

    if (!CreateProcessA(NULL, cmdLine, NULL, NULL, TRUE,
                        CREATE_NO_WINDOW, NULL, NULL, &si, &procInfo)) {
        CloseHandle(hReadPipeOut);
        CloseHandle(hWritePipe);
        hReadPipeOut = NULL;
        logMsg(L"Blad uruchamiania robocopy!");
        return;
    }
    CloseHandle(hWritePipe);

    isCopying = true;
    if (btnStart)  EnableWindow(btnStart->getHandle(), FALSE);
    if (btnCancel) EnableWindow(btnCancel->getHandle(), TRUE);
    if (progressBar) progressBar->setMarquee(true);
    if (txtLog) txtLog->clear();
    if (lblStatus) lblStatus->setText(L"Kopiowanie w toku...");

    wchar_t startMsg[512];
    std::wstring wsrc = StringUtils::utf8ToWide(std::string(1, driveLetter) + ":\\");
    std::wstring wtgt = StringUtils::utf8ToWide(targetPath);
    _snwprintf(startMsg, 511,
        L"====== START KOPIOWANIA ======\r\n\x0179r\x00F3d\x0142o: %ls\r\nCel: %ls\r\n",
        wsrc.c_str(), wtgt.c_str());
    startMsg[511] = 0;
    logMsg(startMsg);

    // Uruchom watek odczytu pipe
    hCopyThread = CreateThread(NULL, 0, ReadPipeThread, NULL, 0, NULL);
}

// ============================================================================
// Anulowanie kopiowania
// ============================================================================
void cancelCopy() {
    if (!isCopying) return;

    int ret = MessageBoxW(window->getHandle(),
        L"Czy na pewno chcesz przerwa\x0107 kopiowanie?",
        L"Potwierdzenie", MB_YESNO | MB_ICONQUESTION);
    if (ret != IDYES) return;

    if (procInfo.hProcess) {
        TerminateProcess(procInfo.hProcess, 1);
    }

    logMsg(L"\r\n====== KOPIOWANIE PRZERWANE ======\r\n");
    if (lblStatus) lblStatus->setText(L"Przerwano");
}
