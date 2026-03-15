// SPDX-License-Identifier: MIT
// Copyright (C) 2026 JAQUBA (https://github.com/JAQUBA)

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
#include <UI/Select/Select.h>
#include <UI/CheckBox/CheckBox.h>
#include <Util/StringUtils.h>
#include <Util/ConfigManager.h>

#include <commctrl.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <mmsystem.h>
#include <shellapi.h>
#include <initguid.h>
DEFINE_GUID(CLSID_FileOpenDialog_local, 0xDC1C5A9C, 0xE88A, 0x4DDE, 0xA5,0xA1, 0x60,0xF8,0x2A,0x20,0xAE,0xF7);
DEFINE_GUID(IID_IFileOpenDialog_local,  0xD57C7288, 0xD4AD, 0x4768, 0xBE,0x02, 0x9D,0x96,0x95,0x32,0xD9,0x60);
#include <cstdio>
#include <ctime>
#include <cstring>
#include <vector>
#include <deque>

// ============================================================================
// Definicje zmiennych globalnych
// ============================================================================
SimpleWindow*   window          = nullptr;
InputField*     inputSource     = nullptr;
InputField*     inputDest       = nullptr;
Button*         btnBrowseSource = nullptr;
Button*         btnBrowseDest   = nullptr;

Select*         selThreads      = nullptr;
Select*         selRetry        = nullptr;
Select*         selShutdownTimeout = nullptr;
CheckBox*       chkMirror       = nullptr;
CheckBox*       chkRestartable  = nullptr;
CheckBox*       chkExcludeJunctions = nullptr;
CheckBox*       chkPurgeExtra   = nullptr;
CheckBox*       chkCopySubdirs  = nullptr;
CheckBox*       chkShutdown     = nullptr;

Label*          lblStatus       = nullptr;
Label*          lblCurrentFile  = nullptr;
Label*          lblFileCount    = nullptr;
Label*          lblDirCount     = nullptr;
Label*          lblBytesCopied  = nullptr;
Label*          lblSpeed        = nullptr;
Label*          lblElapsed      = nullptr;
Label*          lblSkipped      = nullptr;
Label*          lblFailed       = nullptr;
TextArea*       txtLog          = nullptr;
Button*         btnStart        = nullptr;
Button*         btnCancel       = nullptr;
ProgressBar*    progressBar     = nullptr;

bool            isCopying       = false;
HANDLE          hCopyThread     = NULL;
HANDLE          hRobocopyProcess = NULL;

// Opcje robocopy
int             optThreads      = 2;
int             optRetry        = 0;
bool            optMirror       = false;
bool            optRestartable  = true;
bool            optExcludeJunct = true;
bool            optPurgeExtra   = false;
bool            optCopySubdirs  = true;
bool            optShutdown     = false;
int             optShutdownTimeout = 60;

LONG            filesCopied     = 0;
LONG            dirsCopied      = 0;
LONG            filesSkipped    = 0;
LONG            filesFailed     = 0;
LONGLONG        bytesCopied     = 0;
DWORD           copyStartTime   = 0;

std::vector<std::string> threadOptions = {
    "1", "2", "4", "8", "16", "32", "64", "128"
};
std::vector<std::string> retryOptions = {
    "0", "1", "2", "3", "5", "10"
};
std::vector<std::string> shutdownTimeoutOptions = {
    "30", "60", "120", "300"
};

ConfigManager*  config          = nullptr;
bool            isAdmin         = false;
bool            shutdownCountdownActive = false;
DWORD           shutdownStartTime       = 0;

// ============================================================================
// Wykrywanie uprawnien administratora
// ============================================================================
bool isRunningAsAdmin() {
    BOOL admin = FALSE;
    SID_IDENTIFIER_AUTHORITY ntAuth = SECURITY_NT_AUTHORITY;
    PSID adminGroup = NULL;
    if (AllocateAndInitializeSid(&ntAuth, 2,
            SECURITY_BUILTIN_DOMAIN_RID, DOMAIN_ALIAS_RID_ADMINS,
            0, 0, 0, 0, 0, 0, &adminGroup)) {
        CheckTokenMembership(NULL, adminGroup, &admin);
        FreeSid(adminGroup);
    }
    return admin != FALSE;
}

// ============================================================================
// Zapis / odczyt ustawien (INI)
// ============================================================================
void loadSettings() {
    if (!config) return;
    std::string src  = config->getValue("source", "");
    std::string dst  = config->getValue("dest_base", "");
    std::string thr  = config->getValue("threads", "2");
    std::string ret  = config->getValue("retry", "0");

    if (inputSource && !src.empty())  inputSource->setText(src.c_str());
    if (inputDest && !dst.empty())    inputDest->setText(dst.c_str());
    if (selThreads)  selThreads->setText(thr.c_str());
    if (selRetry)    selRetry->setText(ret.c_str());

    if (chkCopySubdirs)      chkCopySubdirs->setChecked(config->getValue("copy_subdirs", "1") == "1");
    if (chkRestartable)      chkRestartable->setChecked(config->getValue("restartable", "1") == "1");
    if (chkExcludeJunctions) chkExcludeJunctions->setChecked(config->getValue("exclude_junct", "1") == "1");
    if (chkMirror)           chkMirror->setChecked(config->getValue("mirror", "0") == "1");
    if (chkPurgeExtra)       chkPurgeExtra->setChecked(config->getValue("purge_extra", "0") == "1");
    if (chkShutdown)         chkShutdown->setChecked(config->getValue("shutdown", "0") == "1");
    if (selShutdownTimeout)  selShutdownTimeout->setText(config->getValue("shutdown_timeout", "60").c_str());
}

void saveSettings() {
    if (!config) return;
    if (inputSource) config->setValue("source", inputSource->getText());
    if (inputDest)   config->setValue("dest_base", inputDest->getText());
    if (selThreads)  config->setValue("threads", selThreads->getText());
    if (selRetry)    config->setValue("retry", selRetry->getText());

    config->setValue("copy_subdirs",  (chkCopySubdirs && chkCopySubdirs->isChecked()) ? "1" : "0");
    config->setValue("restartable",   (chkRestartable && chkRestartable->isChecked()) ? "1" : "0");
    config->setValue("exclude_junct", (chkExcludeJunctions && chkExcludeJunctions->isChecked()) ? "1" : "0");
    config->setValue("mirror",        (chkMirror && chkMirror->isChecked()) ? "1" : "0");
    config->setValue("purge_extra",   (chkPurgeExtra && chkPurgeExtra->isChecked()) ? "1" : "0");
    config->setValue("shutdown",      (chkShutdown && chkShutdown->isChecked()) ? "1" : "0");
    if (selShutdownTimeout) config->setValue("shutdown_timeout", selShutdownTimeout->getText());

    config->saveToFile();
}

// ============================================================================
// Dzwieki powiadomien (Windows system sounds)
// Nieaktywne jesli wlaczone wylaczenie komputera po zakonczeniu
// ============================================================================
void playCompletionSound(bool success) {
    if (optShutdown) return;
    PlaySoundW(success ? L"SystemAsterisk" : L"SystemHand",
               NULL, SND_ALIAS | SND_ASYNC);
}

// ============================================================================
// Wylaczenie komputera — odliczanie i wykonanie
// ============================================================================
static void executeShutdown() {
    STARTUPINFOW si = {};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    PROCESS_INFORMATION pi = {};
    wchar_t cmd[] = L"shutdown /s /t 0 /f";
    CreateProcessW(NULL, cmd, NULL, NULL, FALSE,
                   CREATE_NO_WINDOW, NULL, NULL, &si, &pi);
    if (pi.hProcess) CloseHandle(pi.hProcess);
    if (pi.hThread) CloseHandle(pi.hThread);
}

static void startShutdownCountdown() {
    if (chkShutdown) optShutdown = chkShutdown->isChecked();
    if (selShutdownTimeout) {
        const char* t = selShutdownTimeout->getText();
        if (t && t[0]) optShutdownTimeout = atoi(t);
    }
    shutdownCountdownActive = true;
    shutdownStartTime = GetTickCount();
    if (btnCancel) EnableWindow(btnCancel->getHandle(), TRUE);
}

void cancelShutdownCountdown() {
    shutdownCountdownActive = false;
    if (lblStatus) lblStatus->setText(L"\x26D4 Wy\x0142\x0105" L"czanie anulowane");
    if (btnCancel) EnableWindow(btnCancel->getHandle(), FALSE);
    if (btnStart)  EnableWindow(btnStart->getHandle(), TRUE);
}

void updateShutdownCountdown() {
    if (!shutdownCountdownActive) return;
    DWORD elapsed = (GetTickCount() - shutdownStartTime) / 1000;
    int remaining = optShutdownTimeout - (int)elapsed;
    if (remaining <= 0) {
        shutdownCountdownActive = false;
        logMsg(L"\x26A1 Wy\x0142\x0105" L"czanie komputera...");
        executeShutdown();
        return;
    }
    wchar_t buf[128];
    _snwprintf(buf, 127, L"\x23F3 Wy\x0142\x0105" L"czenie komputera za %d s...", remaining);
    buf[127] = 0;
    if (lblStatus) lblStatus->setText(buf);
}

// ============================================================================
// Formatowanie
// ============================================================================
std::wstring formatBytes(LONGLONG bytes) {
    wchar_t buf[64];
    if (bytes < 1024LL)
        _snwprintf(buf, 63, L"%lld B", bytes);
    else if (bytes < 1024LL * 1024)
        _snwprintf(buf, 63, L"%.1f KB", bytes / 1024.0);
    else if (bytes < 1024LL * 1024 * 1024)
        _snwprintf(buf, 63, L"%.1f MB", bytes / (1024.0 * 1024.0));
    else
        _snwprintf(buf, 63, L"%.2f GB", bytes / (1024.0 * 1024.0 * 1024.0));
    buf[63] = 0;
    return buf;
}

std::wstring formatElapsed(DWORD ms) {
    DWORD sec = ms / 1000;
    DWORD m = sec / 60;
    DWORD s = sec % 60;
    DWORD h = m / 60;
    m = m % 60;
    wchar_t buf[32];
    if (h > 0)
        _snwprintf(buf, 31, L"%lu:%02lu:%02lu", h, m, s);
    else
        _snwprintf(buf, 31, L"%lu:%02lu", m, s);
    buf[31] = 0;
    return buf;
}

// ============================================================================
// Resetowanie statystyk
// ============================================================================
void resetStats() {
    filesCopied = 0;
    dirsCopied  = 0;
    filesSkipped = 0;
    filesFailed = 0;
    bytesCopied = 0;
    copyStartTime = GetTickCount();
}

// ============================================================================
// Folder browse dialog (IFileOpenDialog)
// ============================================================================
std::string browseForFolder(HWND parent, const wchar_t* title) {
    std::string result;
    IFileOpenDialog* pDialog = nullptr;
    HRESULT hr = CoCreateInstance(CLSID_FileOpenDialog_local, NULL, CLSCTX_INPROC_SERVER,
                                  IID_IFileOpenDialog_local, (void**)&pDialog);
    if (SUCCEEDED(hr) && pDialog) {
        DWORD options = 0;
        pDialog->GetOptions(&options);
        pDialog->SetOptions(options | FOS_PICKFOLDERS);
        pDialog->SetTitle(title);

        hr = pDialog->Show(parent);
        if (SUCCEEDED(hr)) {
            IShellItem* pItem = nullptr;
            hr = pDialog->GetResult(&pItem);
            if (SUCCEEDED(hr) && pItem) {
                PWSTR pszPath = nullptr;
                hr = pItem->GetDisplayName(SIGDN_FILESYSPATH, &pszPath);
                if (SUCCEEDED(hr) && pszPath) {
                    result = StringUtils::wideToUtf8(std::wstring(pszPath));
                    CoTaskMemFree(pszPath);
                }
                pItem->Release();
            }
        }
        pDialog->Release();
    }
    return result;
}

// ============================================================================
// Dialog podkatalogu docelowego
// Wyswietla modalne okno z inputem — uzytkownik wpisuje nazwe podkatalogu.
// Zwraca baseDest + "\\" + subfolder, lub pusty string jesli anulowano.
// ============================================================================
struct SubfolderDlgData {
    std::wstring baseDest;
    std::wstring result;
    bool confirmed;
    bool done;
    HWND parentHwnd;
};

static LRESULT CALLBACK SubfolderDlgProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    SubfolderDlgData* data = (SubfolderDlgData*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);

    switch (msg) {
    case WM_CREATE: {
        CREATESTRUCTW* cs = (CREATESTRUCTW*)lParam;
        data = (SubfolderDlgData*)cs->lpCreateParams;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)data);

        // Zaokraglone marginesy
        int m = 16;
        int w = 420;

        // Label z baza
        std::wstring info = L"Katalog bazowy: " + data->baseDest;
        HWND hLbl = CreateWindowExW(0, L"STATIC", info.c_str(),
            WS_CHILD | WS_VISIBLE | SS_LEFT,
            m, 16, w - 2*m, 20, hwnd, NULL, NULL, NULL);
        SendMessageW(hLbl, WM_SETFONT,
            (WPARAM)CreateFontW(15, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET,
                0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI"), TRUE);

        HWND hLbl2 = CreateWindowExW(0, L"STATIC", L"Nazwa podkatalogu:",
            WS_CHILD | WS_VISIBLE | SS_LEFT,
            m, 44, w - 2*m, 20, hwnd, NULL, NULL, NULL);
        SendMessageW(hLbl2, WM_SETFONT,
            (WPARAM)CreateFontW(15, 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET,
                0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI"), TRUE);

        HWND hEdit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
            m, 70, w - 2*m, 26, hwnd, (HMENU)101, NULL, NULL);
        SendMessageW(hEdit, WM_SETFONT,
            (WPARAM)CreateFontW(16, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET,
                0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI"), TRUE);
        SetFocus(hEdit);

        // Przyciski
        HWND hBtnOk = CreateWindowExW(0, L"BUTTON", L"OK",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON,
            w - 2*m - 170, 110, 80, 30, hwnd, (HMENU)IDOK, NULL, NULL);
        HWND hBtnCancel = CreateWindowExW(0, L"BUTTON", L"Anuluj",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP,
            w - 2*m - 80, 110, 80, 30, hwnd, (HMENU)IDCANCEL, NULL, NULL);

        HFONT hFont = CreateFontW(15, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET,
            0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
        SendMessageW(hBtnOk, WM_SETFONT, (WPARAM)hFont, TRUE);
        SendMessageW(hBtnCancel, WM_SETFONT, (WPARAM)hFont, TRUE);
        return 0;
    }
    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK) {
            wchar_t buf[MAX_PATH] = {};
            GetDlgItemTextW(hwnd, 101, buf, MAX_PATH);
            if (data) {
                data->result = buf;
                data->confirmed = true;
            }
            DestroyWindow(hwnd);
            return 0;
        }
        if (LOWORD(wParam) == IDCANCEL) {
            if (data) data->confirmed = false;
            DestroyWindow(hwnd);
            return 0;
        }
        break;
    case WM_KEYDOWN:
        if (wParam == VK_ESCAPE) {
            if (data) data->confirmed = false;
            DestroyWindow(hwnd);
            return 0;
        }
        break;
    case WM_DESTROY:
        if (data && data->parentHwnd) {
            EnableWindow(data->parentHwnd, TRUE);
            SetForegroundWindow(data->parentHwnd);
        }
        if (data) data->done = true;
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

std::string askSubfolder(HWND parent, const std::string& baseDest) {
    static bool registered = false;
    if (!registered) {
        WNDCLASSW wc = {};
        wc.lpfnWndProc   = SubfolderDlgProc;
        wc.hInstance      = GetModuleHandleW(NULL);
        wc.hCursor        = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW);
        wc.hbrBackground  = (HBRUSH)(COLOR_WINDOW + 1);
        wc.lpszClassName  = L"RobocopySubfolderDlg";
        RegisterClassW(&wc);
        registered = true;
    }

    SubfolderDlgData data;
    data.baseDest = StringUtils::utf8ToWide(baseDest);
    data.confirmed = false;
    data.done = false;
    data.parentHwnd = parent;

    int dlgW = 420, dlgH = 190;
    RECT parentRect;
    GetWindowRect(parent, &parentRect);
    int cx = parentRect.left + (parentRect.right - parentRect.left - dlgW) / 2;
    int cy = parentRect.top + (parentRect.bottom - parentRect.top - dlgH) / 2;

    EnableWindow(parent, FALSE);

    HWND hDlg = CreateWindowExW(WS_EX_DLGMODALFRAME | WS_EX_TOPMOST,
        L"RobocopySubfolderDlg", L"Folder docelowy",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
        cx, cy, dlgW, dlgH,
        parent, NULL, GetModuleHandleW(NULL), &data);

    // Modalna petla komunikatow
    MSG msg;
    while (!data.done && GetMessageW(&msg, NULL, 0, 0)) {
        if (msg.message == WM_KEYDOWN && msg.wParam == VK_ESCAPE) {
            data.confirmed = false;
            DestroyWindow(hDlg);
            continue;
        }
        if (IsWindow(hDlg) && IsDialogMessageW(hDlg, &msg)) continue;
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    if (!data.confirmed || data.result.empty()) return "";

    // Zbuduj pelna sciezke: baseDest + "\\" + subfolder
    std::string base = baseDest;
    while (!base.empty() && base.back() == '\\') base.pop_back();
    std::string sub = StringUtils::wideToUtf8(data.result);
    return base + "\\" + sub;
}

// ============================================================================
// Aktualizacja czasu
// ============================================================================
void updateElapsedTime() {
    if (!isCopying || !lblElapsed) return;
    DWORD elapsed = GetTickCount() - copyStartTime;
    lblElapsed->setText(formatElapsed(elapsed).c_str());

    if (lblSpeed && elapsed > 1000) {
        double sec = elapsed / 1000.0;
        double bps = bytesCopied / sec;
        std::wstring spd = formatBytes((LONGLONG)bps) + L"/s";
        lblSpeed->setText(spd.c_str());
    }
}

// ============================================================================
// Rolling log — ostatnie 200 linii w TextArea, pelny log w pliku robocopy
// ============================================================================
static const int MAX_LOG_LINES = 200;
static std::deque<std::wstring> s_logLines;
static bool s_lastLineComplete = true;

// Dodaje tekst (moze zawierac wiele linii) do deque, przycina do MAX_LOG_LINES.
// Sledzi czy ostatnia linia w deque jest kompletna (zakonczyla sie \n)
// aby poprawnie laczyc fragmenty przychodzace z roznych chunkow pliku.
static void addLogLines(const std::wstring& text) {
    size_t start = 0;
    bool firstSegment = true;

    while (start < text.size()) {
        size_t pos = text.find(L'\n', start);

        std::wstring segment;
        bool complete;

        if (pos == std::wstring::npos) {
            segment = text.substr(start);
            complete = false;
        } else {
            segment = text.substr(start, pos - start);
            complete = true;
        }
        if (!segment.empty() && segment.back() == L'\r') segment.pop_back();

        // Pierwszy segment kontynuuje niekompletna poprzednia linie
        if (firstSegment && !s_lastLineComplete && !s_logLines.empty()) {
            s_logLines.back() += segment;
        } else {
            s_logLines.push_back(segment);
        }

        s_lastLineComplete = complete;
        firstSegment = false;

        if (pos == std::wstring::npos) break;
        start = pos + 1;
    }
    // Przytnij do MAX_LOG_LINES
    while ((int)s_logLines.size() > MAX_LOG_LINES) {
        s_logLines.pop_front();
    }
}

// Odswieza TextArea — ustawia caly tekst i przewija na dol
static void refreshLogUI() {
    if (!txtLog) return;
    std::wstring full;
    for (size_t i = 0; i < s_logLines.size(); i++) {
        if (i > 0) full += L"\r\n";
        full += s_logLines[i];
    }
    txtLog->setText(full);
    // Przewin na dol
    SendMessageW(txtLog->getHandle(), WM_VSCROLL, SB_BOTTOM, 0);
}

// ============================================================================
// Logowanie do TextArea
// ============================================================================
void logMsg(const wchar_t* msg) {
    addLogLines(std::wstring(msg) + L"\r\n");
    refreshLogUI();
}

void logMsg(const std::wstring& msg) {
    logMsg(msg.c_str());
}

// ============================================================================
// WM_APP messages
// ============================================================================
#define WM_COPY_LINE    (WM_APP + 200)
#define WM_COPY_DONE    (WM_APP + 201)
#define WM_COPY_STATS   (WM_APP + 203)

// Ostatnio sparsowana nazwa pliku (aktualizowana z watku, czytana z UI w throttle)
static wchar_t s_lastFileName[MAX_PATH] = {};
static volatile LONG s_fileNameDirty = 0;

// ============================================================================
// Parsowanie linii robocopy
// Format robocopy /BYTES: kolumny oddzielone tabulatorem
//   \tTAG\t\tSIZE\tFILENAME
// TAG: "New File", "Newer", "Modified", "New Dir", "*EXTRA File", "same" etc.
// ============================================================================
static void parseLine(const char* line, int len) {
    if (len < 3) return;

    // Wykryj typ operacji
    bool isFileOp   = false;
    bool isNewDir   = (strstr(line, "New Dir") != NULL);
    bool isSkipped  = (strstr(line, "*EXTRA") != NULL || strstr(line, "same") != NULL);
    bool isFailed   = (strstr(line, "FAILED") != NULL || strstr(line, "ERROR") != NULL);

    if (strstr(line, "New File") || strstr(line, "Newer") || strstr(line, "Modified")) {
        isFileOp = true;
    }

    if (isNewDir) {
        InterlockedIncrement(&dirsCopied);
    }
    else if (isFileOp) {
        InterlockedIncrement(&filesCopied);

        // Szukaj rozmiaru — ostatnia liczba przed nazwa pliku
        // Format: tabulatory + tag + tabulatory + rozmiar + tabulatory + nazwa
        const char* p = line;
        LONGLONG lastNumber = 0;
        bool foundNumber = false;

        while (*p) {
            // Przeskocz biale znaki
            while (*p && (*p == ' ' || *p == '\t')) p++;
            if (!*p) break;

            // Jesli cyfra — parsuj liczbe
            if (*p >= '0' && *p <= '9') {
                LONGLONG num = 0;
                while (*p >= '0' && *p <= '9') {
                    num = num * 10 + (*p - '0');
                    p++;
                }
                lastNumber = num;
                foundNumber = true;
            } else {
                // Przeskocz nie-biale znaki (slowo)
                while (*p && *p != ' ' && *p != '\t') p++;
            }
        }
        if (foundNumber && lastNumber > 0) {
            InterlockedExchangeAdd64(&bytesCopied, lastNumber);
        }

        // Nazwa pliku — ostatni segment po ostatnim tabulatorze
        const char* fname = strrchr(line, '\t');
        if (!fname) fname = strrchr(line, ' ');
        if (fname) {
            fname++;
            while (*fname == ' ') fname++;
            if (*fname) {
                // Wyciagnij sama nazwe pliku (po ostatnim backslash)
                const char* nameOnly = strrchr(fname, '\\');
                if (nameOnly) nameOnly++; else nameOnly = fname;
                if (*nameOnly) {
                    std::wstring wname = StringUtils::utf8ToWide(std::string(nameOnly));
                    while (!wname.empty() && (wname.back() == L'\r' || wname.back() == L'\n' || wname.back() == L' '))
                        wname.pop_back();
                    if (!wname.empty()) {
                        wcsncpy(s_lastFileName, wname.c_str(), MAX_PATH - 1);
                        s_lastFileName[MAX_PATH - 1] = 0;
                        InterlockedExchange(&s_fileNameDirty, 1);
                    }
                }
            }
        }
    }
    else if (isSkipped) {
        InterlockedIncrement(&filesSkipped);
    }
    else if (isFailed) {
        InterlockedIncrement(&filesFailed);
    }
}

// ============================================================================
// Rozwiazywanie sciezki dysku sieciowego do UNC
// Dysk mapowany Z: → \\serwer\udzial (potrzebne dla elevated robocopy)
// ============================================================================
typedef DWORD (WINAPI *WNetGetConnectionA_t)(LPCSTR, LPSTR, LPDWORD);
static WNetGetConnectionA_t pWNetGetConnectionA = nullptr;

static std::string resolveToUNC(const std::string& path) {
    if (path.size() < 2 || path[1] != ':') return path;

    if (!pWNetGetConnectionA) {
        HMODULE hMpr = LoadLibraryW(L"mpr.dll");
        if (hMpr) pWNetGetConnectionA = (WNetGetConnectionA_t)GetProcAddress(hMpr, "WNetGetConnectionA");
    }
    if (!pWNetGetConnectionA) return path;

    char drive[3] = { path[0], ':', '\0' };
    char uncBuf[MAX_PATH * 2] = {};
    DWORD uncSize = sizeof(uncBuf);
    if (pWNetGetConnectionA(drive, uncBuf, &uncSize) == NO_ERROR && uncBuf[0]) {
        return std::string(uncBuf) + path.substr(2);
    }
    return path;
}

// ============================================================================
// Watek monitorujacy plik logu robocopy (file tailing)
// ============================================================================
static volatile bool tailThreadStop = false;

static DWORD WINAPI FileTailThread(LPVOID param) {
    wchar_t* wLogPath = (wchar_t*)param;

    // Poczekaj az robocopy utworzy plik logu
    HANDLE hFile = INVALID_HANDLE_VALUE;
    for (int i = 0; i < 100 && !tailThreadStop; i++) {
        hFile = CreateFileW(wLogPath, GENERIC_READ,
            FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
            NULL, OPEN_EXISTING, 0, NULL);
        if (hFile != INVALID_HANDLE_VALUE) break;
        Sleep(100);
    }

    std::string lineAccum;
    std::string pendingLog;
    char buffer[8192];
    DWORD lastUIUpdate = GetTickCount();
    const DWORD UI_UPDATE_INTERVAL = 500; // ms

    if (hFile != INVALID_HANDLE_VALUE) {
        while (!tailThreadStop) {
            DWORD bytesRead = 0;
            BOOL readOK = ReadFile(hFile, buffer, sizeof(buffer) - 1, &bytesRead, NULL);

            if (readOK && bytesRead > 0) {
                buffer[bytesRead] = '\0';

                // Parsuj linie do statystyk
                lineAccum.append(buffer, bytesRead);
                size_t pos;
                while ((pos = lineAccum.find('\n')) != std::string::npos) {
                    std::string line = lineAccum.substr(0, pos);
                    lineAccum.erase(0, pos + 1);
                    if (!line.empty() && line.back() == '\r') line.pop_back();
                    parseLine(line.c_str(), (int)line.size());
                }

                // Akumuluj tekst logu
                pendingLog.append(buffer, bytesRead);

                // Wysylaj do UI co UI_UPDATE_INTERVAL ms (throttle)
                DWORD now = GetTickCount();
                if (now - lastUIUpdate >= UI_UPDATE_INTERVAL) {
                    if (!pendingLog.empty()) {
                        std::wstring wtext = StringUtils::utf8ToWide(pendingLog);
                        wchar_t* copy = new wchar_t[wtext.size() + 1];
                        wcscpy(copy, wtext.c_str());
                        PostMessageW(window->getHandle(), WM_COPY_LINE, (WPARAM)copy, 0);
                        pendingLog.clear();
                    }
                    PostMessageW(window->getHandle(), WM_COPY_STATS, 0, 0);
                    lastUIUpdate = now;
                }
            } else {
                // Flush pending log na ekran
                if (!pendingLog.empty()) {
                    std::wstring wtext = StringUtils::utf8ToWide(pendingLog);
                    wchar_t* copy = new wchar_t[wtext.size() + 1];
                    wcscpy(copy, wtext.c_str());
                    PostMessageW(window->getHandle(), WM_COPY_LINE, (WPARAM)copy, 0);
                    PostMessageW(window->getHandle(), WM_COPY_STATS, 0, 0);
                    pendingLog.clear();
                    lastUIUpdate = GetTickCount();
                }

                // Sprawdz czy proces zakonczony
                if (hRobocopyProcess) {
                    DWORD waitResult = WaitForSingleObject(hRobocopyProcess, 0);
                    if (waitResult == WAIT_OBJECT_0) {
                        // Proces zakonczony — przeczytaj reszte danych
                        Sleep(300);
                        while (ReadFile(hFile, buffer, sizeof(buffer) - 1, &bytesRead, NULL) && bytesRead > 0) {
                            buffer[bytesRead] = '\0';
                            lineAccum.append(buffer, bytesRead);
                            pendingLog.append(buffer, bytesRead);
                            size_t p2;
                            while ((p2 = lineAccum.find('\n')) != std::string::npos) {
                                std::string line = lineAccum.substr(0, p2);
                                lineAccum.erase(0, p2 + 1);
                                if (!line.empty() && line.back() == '\r') line.pop_back();
                                parseLine(line.c_str(), (int)line.size());
                            }
                        }
                        // Wyslij ostatni fragment
                        if (!pendingLog.empty()) {
                            std::wstring wtext = StringUtils::utf8ToWide(pendingLog);
                            wchar_t* copy = new wchar_t[wtext.size() + 1];
                            wcscpy(copy, wtext.c_str());
                            PostMessageW(window->getHandle(), WM_COPY_LINE, (WPARAM)copy, 0);
                            PostMessageW(window->getHandle(), WM_COPY_STATS, 0, 0);
                            pendingLog.clear();
                        }
                        break;
                    }
                } else {
                    break;
                }
                Sleep(150);
            }
        }

        // Parsuj pozostale linie
        if (!lineAccum.empty()) {
            parseLine(lineAccum.c_str(), (int)lineAccum.size());
        }
        CloseHandle(hFile);
    }

    DWORD exitCode = 0;
    if (hRobocopyProcess) {
        WaitForSingleObject(hRobocopyProcess, INFINITE);
        GetExitCodeProcess(hRobocopyProcess, &exitCode);
        CloseHandle(hRobocopyProcess);
        hRobocopyProcess = NULL;
    }

    delete[] wLogPath;
    PostMessageW(window->getHandle(), WM_COPY_DONE, (WPARAM)exitCode, 0);
    return 0;
}

// ============================================================================
// Aktualizacja etykiet statystyk
// ============================================================================
static void refreshStatsUI() {
    wchar_t buf[64];

    if (lblFileCount) {
        _snwprintf(buf, 63, L"%ld", (long)filesCopied);
        buf[63] = 0;
        lblFileCount->setText(buf);
    }
    if (lblDirCount) {
        _snwprintf(buf, 63, L"%ld", (long)dirsCopied);
        buf[63] = 0;
        lblDirCount->setText(buf);
    }
    if (lblBytesCopied) {
        lblBytesCopied->setText(formatBytes(bytesCopied).c_str());
    }
    if (lblSkipped) {
        _snwprintf(buf, 63, L"%ld", (long)filesSkipped);
        buf[63] = 0;
        lblSkipped->setText(buf);
    }
    if (lblFailed) {
        _snwprintf(buf, 63, L"%ld", (long)filesFailed);
        buf[63] = 0;
        lblFailed->setText(buf);
    }
}

// ============================================================================
// Hook WindowProc
// ============================================================================
static LRESULT CALLBACK CopySubclassProc(HWND hwnd, UINT msg, WPARAM wParam,
                                          LPARAM lParam, UINT_PTR, DWORD_PTR) {
    if (msg == WM_COPY_LINE) {
        wchar_t* text = (wchar_t*)wParam;
        if (text) {
            addLogLines(text);
            refreshLogUI();
            delete[] text;
        }
        return 0;
    }
    if (msg == WM_COPY_STATS) {
        refreshStatsUI();
        // Aktualizuj nazwe pliku z bufora watku
        if (InterlockedExchange(&s_fileNameDirty, 0)) {
            if (lblCurrentFile) lblCurrentFile->setText(s_lastFileName);
        }
        return 0;
    }
    if (msg == WM_COPY_DONE) {
        DWORD exitCode = (DWORD)wParam;
        isCopying = false;
        if (btnStart)  EnableWindow(btnStart->getHandle(), TRUE);
        if (btnCancel) EnableWindow(btnCancel->getHandle(), FALSE);

        refreshStatsUI();
        updateElapsedTime();

        if (progressBar) {
            progressBar->setMarquee(false);
            progressBar->setProgress(100);
            if (exitCode <= 3)
                progressBar->setColor(CLR_GREEN);
            else
                progressBar->setColor(CLR_RED);
        }

        wchar_t buf[512];
        DWORD elapsed = GetTickCount() - copyStartTime;
        std::wstring elStr = formatElapsed(elapsed);
        std::wstring sizeStr = formatBytes(bytesCopied);
        _snwprintf(buf, 511,
            L"\r\n====== KOPIOWANIE ZAKO\x0143CZONE (kod: %lu) ======\r\n"
            L"Pliki: %ld | Katalogi: %ld | Pomini\x0119te: %ld | B\x0142\x0119" L"dy: %ld\r\n"
            L"Skopiowano: %ls | Czas: %ls\r\n",
            exitCode, (long)filesCopied, (long)dirsCopied,
            (long)filesSkipped, (long)filesFailed,
            sizeStr.c_str(), elStr.c_str());
        buf[511] = 0;
        logMsg(buf);

        if (exitCode <= 3) {
            if (lblStatus) lblStatus->setText(L"\x2705 Zako\x0144czono pomy\x015Blnie");
            if (lblCurrentFile) lblCurrentFile->setText(L"---");
            if (chkShutdown && chkShutdown->isChecked()) {
                startShutdownCountdown();
            } else {
                playCompletionSound(true);
            }
        } else {
            if (lblStatus) lblStatus->setText(L"\x274C Zako\x0144czono z b\x0142\x0119" L"dami");
            playCompletionSound(false);
        }
        if (lblSpeed) lblSpeed->setText(L"---");
        return 0;
    }
    return DefSubclassProc(hwnd, msg, wParam, lParam);
}

// ============================================================================
// Instalacja subclass proc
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
    std::string baseDest = inputDest->getText();

    if (source.empty()) {
        MessageBoxW(window->getHandle(),
            L"Wybierz folder \x017A" L"r\x00F3" L"d\x0142owy!",
            L"B\x0142\x0105" L"d", MB_ICONWARNING);
        return;
    }
    if (baseDest.empty()) {
        MessageBoxW(window->getHandle(),
            L"Wybierz folder docelowy!",
            L"B\x0142\x0105" L"d", MB_ICONWARNING);
        return;
    }

    // Dialog podkatalogu docelowego
    std::string dest = askSubfolder(window->getHandle(), baseDest);
    if (dest.empty()) return;  // anulowano

    // Sprawdz czy sciezka zrodlowa istnieje
    DWORD attr = GetFileAttributesA(source.c_str());
    if (attr == INVALID_FILE_ATTRIBUTES || !(attr & FILE_ATTRIBUTE_DIRECTORY)) {
        MessageBoxW(window->getHandle(),
            L"Folder \x017A" L"r\x00F3" L"d\x0142owy nie istnieje!",
            L"B\x0142\x0105" L"d", MB_ICONERROR);
        return;
    }

    // Pobierz opcje z UI
    if (selThreads) {
        const char* t = selThreads->getText();
        if (t && t[0]) optThreads = atoi(t);
        if (optThreads < 1) optThreads = 1;
        if (optThreads > 128) optThreads = 128;
    }
    if (selRetry) {
        const char* r = selRetry->getText();
        if (r && r[0]) optRetry = atoi(r);
    }
    if (chkMirror)           optMirror       = chkMirror->isChecked();
    if (chkRestartable)      optRestartable  = chkRestartable->isChecked();
    if (chkExcludeJunctions) optExcludeJunct = chkExcludeJunctions->isChecked();
    if (chkPurgeExtra)       optPurgeExtra   = chkPurgeExtra->isChecked();
    if (chkCopySubdirs)      optCopySubdirs  = chkCopySubdirs->isChecked();

    ensureSubclass();
    resetStats();
    saveSettings();

    // Stworz folder docelowy
    CreateDirectoryA(dest.c_str(), NULL);

    // Data na potrzeby loga
    time_t now = time(NULL);
    struct tm tmNow;
    localtime_s(&tmNow, &now);
    char datestamp[32];
    _snprintf(datestamp, 31, "%04d-%02d-%02d",
              tmNow.tm_year + 1900, tmNow.tm_mon + 1, tmNow.tm_mday);
    datestamp[31] = 0;

    // Nazwa pliku logu — uzyj ostatniego folderu z dest
    const char* lastSep = strrchr(dest.c_str(), '\\');
    std::string logName = lastSep ? std::string(lastSep + 1) : dest;
    char logPath[512];
    _snprintf(logPath, 511, "%s-%s.log", logName.c_str(), datestamp);
    logPath[511] = 0;

    // Rozwiaz sciezki sieciowe do UNC (dyski mapowane → \\serwer\udzial)
    std::string src_unc = resolveToUNC(source);
    std::string dst_unc = resolveToUNC(dest);

    // Jesli sciezka konczy sie na '\', podwajamy aby uniknac eskejpowania cudzyslow
    std::string srcQuoted = src_unc;
    std::string dstQuoted = dst_unc;
    if (!srcQuoted.empty() && srcQuoted.back() == '\\') srcQuoted += '\\';
    if (!dstQuoted.empty() && dstQuoted.back() == '\\') dstQuoted += '\\';

    // Absolutna sciezka do pliku logu (w katalogu .exe)
    char exeDir[MAX_PATH] = {};
    GetModuleFileNameA(NULL, exeDir, MAX_PATH);
    char* pLastSlash = strrchr(exeDir, '\\');
    if (pLastSlash) *(pLastSlash + 1) = '\0';
    std::string absLogPath = std::string(exeDir) + logPath;

    // Budowanie argumentow robocopy
    std::string args = "\"" + srcQuoted + "\" \"" + dstQuoted + "\" *.*";

    if (optRestartable) args += " /ZB";
    if (optMirror) {
        args += " /MIR";
    } else {
        if (optCopySubdirs) args += " /E";
        if (optPurgeExtra)  args += " /PURGE";
    }
    if (optExcludeJunct) args += " /XJ";

    char numBuf[16];
    _snprintf(numBuf, 15, " /R:%d", optRetry); numBuf[15] = 0;
    args += numBuf;
    args += " /W:0";

    _snprintf(numBuf, 15, " /MT:%d", optThreads); numBuf[15] = 0;
    args += numBuf;

    args += " /A-:RSH /BYTES /NP";

    args += " /LOG+:\"";
    args += absLogPath;
    args += "\"";

    std::wstring wArgs = StringUtils::utf8ToWide(args);

    // Uruchomienie robocopy z uprawnieniami administratora (UAC)
    SHELLEXECUTEINFOW sei = {};
    sei.cbSize = sizeof(sei);
    sei.fMask = SEE_MASK_NOCLOSEPROCESS;
    sei.hwnd = window->getHandle();
    sei.lpVerb = L"runas";
    sei.lpFile = L"robocopy.exe";
    sei.lpParameters = wArgs.c_str();
    sei.nShow = SW_HIDE;

    if (!ShellExecuteExW(&sei)) {
        DWORD err = GetLastError();
        if (err == ERROR_CANCELLED) {
            logMsg(L"UAC \u2014 odmowa uprawnie\x0144. Kopiowanie anulowane.");
        } else {
            logMsg(L"B\x0142\x0105" L"d uruchamiania robocopy!");
        }
        return;
    }

    hRobocopyProcess = sei.hProcess;
    isCopying = true;
    tailThreadStop = false;
    if (btnStart)  EnableWindow(btnStart->getHandle(), FALSE);
    if (btnCancel) EnableWindow(btnCancel->getHandle(), TRUE);
    if (progressBar) {
        progressBar->setProgress(0);
        progressBar->setColor(CLR_GREEN);
        progressBar->setMarquee(true);
    }
    if (txtLog) txtLog->clear();
    s_logLines.clear();
    s_lastLineComplete = true;
    if (lblStatus) lblStatus->setText(L"\x23F3 Kopiowanie w toku...");
    if (lblCurrentFile) lblCurrentFile->setText(L"Skanowanie...");
    refreshStatsUI();

    // Log komendy
    std::wstring wcmd = L"robocopy " + wArgs;
    std::wstring wsrc = StringUtils::utf8ToWide(source);
    std::wstring wdst = StringUtils::utf8ToWide(dest);
    wchar_t startMsg[1024];
    _snwprintf(startMsg, 1023,
        L"====== START KOPIOWANIA ======\r\n"
        L"\x0179" L"r\x00F3" L"d\x0142o: %ls\r\nCel: %ls\r\n"
        L"Komenda: %ls\r\n"
        L"W\x0105tki: %d | Ponowienia: %d\r\n",
        wsrc.c_str(), wdst.c_str(), wcmd.c_str(),
        optThreads, optRetry);
    startMsg[1023] = 0;
    logMsg(startMsg);

    // Uruchomienie watku monitorujacego plik logu
    std::wstring wLogPath = StringUtils::utf8ToWide(absLogPath);
    wchar_t* threadLogPath = new wchar_t[wLogPath.size() + 1];
    wcscpy(threadLogPath, wLogPath.c_str());
    hCopyThread = CreateThread(NULL, 0, FileTailThread, threadLogPath, 0, NULL);
}

// ============================================================================
// Anulowanie kopiowania
// ============================================================================
void cancelCopy() {
    if (shutdownCountdownActive) {
        cancelShutdownCountdown();
        return;
    }
    if (!isCopying) return;

    int ret = MessageBoxW(window->getHandle(),
        L"Czy na pewno chcesz przerwa\x0107 kopiowanie?",
        L"Potwierdzenie", MB_YESNO | MB_ICONQUESTION);
    if (ret != IDYES) return;

    if (hRobocopyProcess) {
        TerminateProcess(hRobocopyProcess, 1);
    }
    tailThreadStop = true;

    logMsg(L"\r\n====== KOPIOWANIE PRZERWANE ======\r\n");
    if (lblStatus) lblStatus->setText(L"\x26A0 Przerwano");
}
