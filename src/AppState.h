// SPDX-License-Identifier: MIT
// Copyright (C) 2026 JAQUBA (https://github.com/JAQUBA)

// ============================================================================
// AppState — Globalny stan aplikacji, zmienne wspoldzielone, funkcje pomocnicze
// ============================================================================
#ifndef APP_STATE_H
#define APP_STATE_H

#include <windows.h>
#include <string>
#include <vector>

// Forward declarations
class SimpleWindow;
class Label;
class InputField;
class TextArea;
class Button;
class ProgressBar;
class Select;
class CheckBox;
class ConfigManager;

// ============================================================================
// Komponenty UI — konfiguracja sciezek
// ============================================================================
extern SimpleWindow*   window;
extern InputField*     inputSource;
extern InputField*     inputDest;
extern Button*         btnBrowseSource;
extern Button*         btnBrowseDest;

// ============================================================================
// Komponenty UI — opcje robocopy
// ============================================================================
extern Select*         selThreads;
extern Select*         selRetry;
extern Select*         selShutdownTimeout;
extern CheckBox*       chkMirror;
extern CheckBox*       chkRestartable;
extern CheckBox*       chkExcludeJunctions;
extern CheckBox*       chkPurgeExtra;
extern CheckBox*       chkCopySubdirs;
extern CheckBox*       chkShutdown;

// ============================================================================
// Komponenty UI — status i postep
// ============================================================================
extern Label*          lblStatus;
extern Label*          lblCurrentFile;
extern Label*          lblFileCount;
extern Label*          lblDirCount;
extern Label*          lblBytesCopied;
extern Label*          lblSpeed;
extern Label*          lblElapsed;
extern Label*          lblSkipped;
extern Label*          lblFailed;
extern TextArea*       txtLog;
extern Button*         btnStart;
extern Button*         btnCancel;
extern ProgressBar*    progressBar;

// ============================================================================
// Stan kopiowania
// ============================================================================
extern bool            isCopying;
extern HANDLE          hCopyThread;
extern HANDLE          hRobocopyProcess;

// Opcje robocopy (biezace wartosci)
extern int             optThreads;       // /MT:N
extern int             optRetry;         // /R:N
extern bool            optMirror;        // /MIR (zamiast /E)
extern bool            optRestartable;   // /ZB
extern bool            optExcludeJunct;  // /XJ
extern bool            optPurgeExtra;    // /PURGE
extern bool            optCopySubdirs;   // /E
extern bool            optShutdown;      // Wylaczenie komputera po zakonczeniu
extern int             optShutdownTimeout; // Timeout wylaczenia (sekundy)

// Statystyki kopiowania (aktualizowane z watku parsujacego)
extern LONG            filesCopied;
extern LONG            dirsCopied;
extern LONG            filesSkipped;
extern LONG            filesFailed;
extern LONGLONG        bytesCopied;
extern DWORD           copyStartTime;

// Listy dla Select
extern std::vector<std::string> threadOptions;
extern std::vector<std::string> retryOptions;
extern std::vector<std::string> shutdownTimeoutOptions;

// Konfiguracja (INI)
extern ConfigManager* config;
extern bool isAdmin;

// Shutdown countdown
extern bool shutdownCountdownActive;
extern DWORD shutdownStartTime;

// ============================================================================
// Funkcje
// ============================================================================
void startCopy();
void cancelCopy();
void logMsg(const wchar_t* msg);
void logMsg(const std::wstring& msg);
void updateElapsedTime();
void resetStats();
void loadSettings();
void saveSettings();
bool isRunningAsAdmin();
void playCompletionSound(bool success);
void updateShutdownCountdown();
void cancelShutdownCountdown();
std::string askSubfolder(HWND parent, const std::string& baseDest);
std::string browseForFolder(HWND parent, const wchar_t* title);
std::wstring formatBytes(LONGLONG bytes);
std::wstring formatElapsed(DWORD ms);

#endif // APP_STATE_H
