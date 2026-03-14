// ============================================================================
// AppState — Globalny stan aplikacji, zmienne wspoldzielone, funkcje pomocnicze
// ============================================================================
#ifndef APP_STATE_H
#define APP_STATE_H

#include <windows.h>
#include <string>

// Forward declarations
class SimpleWindow;
class Label;
class InputField;
class TextArea;
class Button;
class ProgressBar;

// ============================================================================
// Komponenty UI
// ============================================================================
extern SimpleWindow*   window;
extern InputField*     inputSource;
extern InputField*     inputDest;
extern Label*          lblTargetPath;
extern Label*          lblStatus;
extern TextArea*       txtLog;
extern Button*         btnStart;
extern Button*         btnCancel;
extern ProgressBar*    progressBar;

// ============================================================================
// Stan kopiowania
// ============================================================================
extern bool            isCopying;
extern HANDLE          hCopyThread;
extern HANDLE          hReadPipeOut;
extern PROCESS_INFORMATION procInfo;

// Sciezki
extern std::string     basePath;

// ============================================================================
// Funkcje
// ============================================================================
void updateTargetPath();
void startCopy();
void cancelCopy();
void logMsg(const wchar_t* msg);
void logMsg(const std::wstring& msg);

#endif // APP_STATE_H
