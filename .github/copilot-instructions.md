# Copilot Instructions — RobocopyGUI

## Project Description

Native Windows desktop application (C++) providing a graphical interface for **robocopy** file copying. Features folder browser dialogs for source/destination selection, configurable robocopy options (threads, retries, mirror, restartable mode, junction exclusion), real-time progress tracking with statistics, and a dark-themed UI.

Runs at user level (`asInvoker`) — mapped network drives (e.g. Z:) are visible in browse dialogs. Robocopy is launched **elevated** via `ShellExecuteEx` + `runas` (UAC prompt per copy) with `/ZB` (backup + restartable mode). Mapped drive paths are auto-converted to UNC (`Z:\Odzysk` → `\\server\share\Odzysk`) so the elevated robocopy can access them.

## Architecture

```
RobocopyGUI/
├── platformio.ini            # PlatformIO config (platform: JQB_MinGW)
├── app.manifest              # Windows manifest (asInvoker + Common Controls v6)
├── resources.rc              # Windows resources (icon + manifest)
├── resources/
│   └── icon.ico              # Application icon
├── .github/
│   └── copilot-instructions.md  # This file
└── src/
    ├── main.cpp              # setup() / loop() — window creation, elapsed time polling
    ├── AppState.h            # Global state declarations (UI pointers, options, stats)
    ├── AppState.cpp          # Implementation: browseForFolder, startCopy, cancelCopy, parseLine, log file tailing thread
    ├── AppUI.h               # createUI() declaration
    ├── AppUI.cpp             # UI layout with dark theme (paths, options, controls, stats, log)
    └── theme.h               # Catppuccin Mocha-inspired color palette (CLR_* defines)
```

### Module Responsibilities

| Module | Responsibility |
|--------|---------------|
| **main.cpp** | `setup()` / `loop()` — ConfigManager + admin detection, window init (780×750), COM init, settings load, elapsed time polling (500ms), shutdown countdown polling |
| **AppState** | Global variables, `browseForFolder()` (IFileOpenDialog via COM), `askSubfolder()` (modal subfolder dialog), `startCopy()` (subfolder prompt → UNC resolve → robocopy args → ShellExecuteEx runas), `cancelCopy()`, `parseLine()`, `FileTailThread()` (log file tailing → PostMessage), `CopySubclassProc()` (WM_APP handler), `resolveToUNC()` (drive letter → UNC), `loadSettings()` / `saveSettings()` (INI persistence), `isRunningAsAdmin()`, `playCompletionSound()`, `updateShutdownCountdown()`, stats tracking |
| **AppUI** | `createUI(SimpleWindow*)` — all UI components with dark theme, `disableVisualStyles()` helper for CheckBox/Select classic rendering |
| **theme.h** | Color defines: CLR_BG, CLR_SURFACE, CLR_TEXT, CLR_ACCENT, CLR_GREEN, CLR_RED, CLR_YELLOW, CLR_TEAL, CLR_PEACH, CLR_MAUVE, CLR_BTN_BG, CLR_BTN_HOVER |

## Tech Stack

- **Language**: C++17
- **Build system**: PlatformIO (`platform = native` via JQB_MinGW)
- **UI framework**: [JQB_WindowsLib](https://github.com/JAQUBA/JQB_WindowsLib) — lightweight Win32 UI library
- **File copy engine**: Windows `robocopy.exe` (launched elevated via `ShellExecuteExW` + `runas`)
- **Target platform**: Windows 10+ (x64)

## Coding Conventions

- Comments and UI text in **Polish**
- Code identifiers in **English**
- Polish characters via `\xNNNN` Unicode escapes with string literal concatenation (avoid hex-eating-next-chars)
- Indentation: 4 spaces
- Explicit Wide WinAPI: `CreateWindowExW`, `MessageBoxW`, `LoadCursorW` etc.
- No `std::thread` (use `CreateThread`), no `std::to_wstring` (use `jqb_compat::to_wstring`)
- Section comments: `// --- ... ---` or `// =========`

## Robocopy Integration

### Command Building

`startCopy()` builds the robocopy command from UI options:

```
robocopy "SOURCE" "DEST" *.* /ZB [/E|/MIR] [/XJ] /R:N /W:0 /MT:N /A-:RSH /BYTES /NP /LOG+:"name-date.log"
```

| Flag | Option variable | UI control |
|------|----------------|------------|
| `/ZB` | `optRestartable` | CheckBox "Tryb restartowy (/ZB)" — always uses backup mode (elevated) |
| `/E` | `optCopySubdirs` | CheckBox "Kopiuj podkatalogi" |
| `/MIR` | `optMirror` | CheckBox "Lustrzana kopia" (overrides /E and /PURGE) |
| `/XJ` | `optExcludeJunct` | CheckBox "Wyklucz junctions" |
| `/PURGE` | `optPurgeExtra` | CheckBox "Usuń nadmiarowe" |
| `/R:N` | `optRetry` | Select (0,1,2,3,5,10) |
| `/MT:N` | `optThreads` | Select (1,2,4,8,16,32,64,128) |

### Elevated Process & Log File Tailing Architecture

```
ShellExecuteExW(runas, robocopy, args)
    ├── UAC prompt → elevated robocopy process
    │       └── /LOG+:"abs_path.log" (file output)
    │
    └── FileTailThread (CreateThread)
            ├── opens log file (FILE_SHARE_READ|WRITE)
            ├── polls for new content (150ms)
            ├── parseLine() → stats (InterlockedIncrement)
            └── PostMessage(WM_APP+N) → CopySubclassProc
                    ├── WM_COPY_LINE  (+200) → txtLog->append
                    ├── WM_COPY_FILE  (+202) → lblCurrentFile
                    ├── WM_COPY_STATS (+203) → refreshStatsUI
                    └── WM_COPY_DONE  (+201) → final summary
```

> **UNC Resolution:** `resolveToUNC()` converts mapped drive paths (e.g. `Z:\Odzysk`) to UNC paths (e.g. `\\server\share\Odzysk`) using `WNetGetConnectionA` from `mpr.dll` (dynamically loaded). This is needed because the elevated robocopy process doesn't see the user's mapped drives.

### Robocopy Exit Codes

| Code | Meaning | UI behavior |
|------|---------|-------------|
| 0-3 | Success (no errors) | Green progress bar, ✅ status |
| 4+ | Errors occurred | Red progress bar, ❌ status |

## UI Layout

```
┌─ Robocopy GUI ──────────────────────────── 780×750 ┐
│ ▶ ŚCIEŻKI                                          │
│ Źródło: [InputField path        ] [Przeglądaj...]  │
│ Cel (baza): [InputField base path ] [Przeglądaj...]│
│ ──────────────────────────────────────────────────  │
│ ▶ OPCJE KOPIOWANIA                                  │
│ Wątki: [Select▼] Ponowienia: [Select▼]             │
│ ☑ Kopiuj podkatalogi  ☑ Tryb restartowy  ☑ XJ     │
│ ☐ Lustrzana kopia     ☐ Usuń nadmiarowe            │
│ ☐ Wyłącz komputer po zakończeniu  Timeout: [60▼] s │
│ ──────────────────────────────────────────────────  │
│ ▶ KONTROLA                                          │
│ [Rozpocznij kopiowanie] [Przerwij]  Status: ...    │
│ ═══════════ ProgressBar (marquee) ═══════════      │
│ Aktualny plik: file.txt                             │
│ ──────────────────────────────────────────────────  │
│ ▶ STATYSTYKI                                        │
│ Pliki: 42    Katalogi: 5    Rozmiar: 1.2 GB        │
│ Pominięte: 0 Błędy: 0      Prędkość: 50 MB/s      │
│ Czas: 0:25                                          │
│ ──────────────────────────────────────────────────  │
│ ▶ LOG ROBOCOPY                                      │
│ ┌──────────── TextArea (Consolas 10) ───────────┐  │
│ │ robocopy output...                             │  │
│ └────────────────────────────────────────────────┘  │
└─────────────────────────────────────────────────────┘
```

### Dark Theme (Catppuccin Mocha)

Defined in `theme.h`:

| Constant | RGB | Purpose |
|----------|-----|---------|
| `CLR_BG` | (24, 24, 37) | Window background |
| `CLR_SURFACE` | (36, 36, 52) | Surface elements (inputs, log) |
| `CLR_SURFACE2` | (49, 50, 68) | Secondary surface |
| `CLR_TEXT` | (205, 214, 244) | Primary text |
| `CLR_SUBTEXT` | (166, 173, 200) | Secondary text |
| `CLR_ACCENT` | (137, 180, 250) | Section headers |
| `CLR_GREEN` | (166, 227, 161) | Start button, success |
| `CLR_RED` | (243, 139, 168) | Stop button, errors |
| `CLR_YELLOW` | (249, 226, 175) | Size values |
| `CLR_TEAL` | (148, 226, 213) | Status text |
| `CLR_PEACH` | (250, 179, 135) | Speed values |
| `CLR_MAUVE` | (203, 166, 247) | Time values |

## Folder Browse Dialog

Uses `IFileOpenDialog` (COM Shell API) with `FOS_PICKFOLDERS` for folder selection:

```cpp
std::string browseForFolder(HWND parent, const wchar_t* title);
```

Requires `CoInitializeEx(NULL, COINIT_APARTMENTTHREADED)` in `setup()` for COM.

> **MinGW GUID workaround:** MinGW lacks `uuid.lib`, so `CLSID_FileOpenDialog` and `IID_IFileOpenDialog` are defined locally via `DEFINE_GUID` in `AppState.cpp` (with `#include <initguid.h>`).

### Network Drives & Paths

The app runs at user level (`asInvoker`) so mapped network drives (e.g. Z:) are visible in the browse dialog. UNC paths (e.g. `\\server\share`) can also be typed directly in the InputField. When copying, paths are auto-resolved to UNC for the elevated robocopy process.

## Thread Safety

- Robocopy log file is tailed in a dedicated `FileTailThread` (CreateThread)
- Stats updated via `InterlockedIncrement` / `InterlockedExchangeAdd64`
- UI updates via `PostMessage(WM_APP + N)` → handled in `CopySubclassProc` (main thread)
- Dynamically allocated `wchar_t*` passed via `wParam`, freed by receiver
- `tailThreadStop` volatile flag signals thread to exit on cancel

## Subfolder Dialog

When clicking "Rozpocznij kopiowanie", a modal dialog appears asking for the destination subfolder name. The final destination path = `baseDest + "\\" + subfolder`. If the user cancels, the copy is aborted.

Example: base dest = `Z:\Odzysk`, user types `Test` → final dest = `Z:\Odzysk\Test`.

## Admin Detection

`isRunningAsAdmin()` checks for `DOMAIN_ALIAS_RID_ADMINS` membership via `CheckTokenMembership`. Informational only — robocopy is always elevated via `ShellExecuteEx` + `runas` with UAC prompt, always using `/ZB`.

## Configuration (robocopy_gui.ini)

File managed by `ConfigManager` (auto-load in constructor, auto-save in destructor). Settings saved on each copy start and on window close.

| Key | Description | Default |
|-----|-------------|---------|
| `source` | Last used source path | (empty) |
| `dest_base` | Base destination path (e.g. `Z:\Odzysk`) | (empty) |
| `threads` | Thread count (`/MT:N`) | `2` |
| `retry` | Retry count (`/R:N`) | `0` |
| `copy_subdirs` | Copy subdirectories (`/E`) | `1` |
| `restartable` | Restartable mode (`/Z` or `/ZB`) | `1` |
| `exclude_junct` | Exclude junctions (`/XJ`) | `1` |
| `mirror` | Mirror mode (`/MIR`) | `0` |
| `shutdown` | Shutdown PC after copy | `0` |
| `shutdown_timeout` | Shutdown countdown (seconds) | `60` |

## Copilot Guidelines

1. **C++17** — added automatically by library compile_resources.py
2. **Three main functions:** `init()`, `setup()`, `loop()` — global, not in a class
3. **SimpleWindow is singleton** — do not create a second one
4. **Elevated robocopy** — GUI is `asInvoker` (sees network drives), robocopy is elevated via `ShellExecuteExW` + `runas` (UAC prompt per copy). Always uses `/ZB`. Paths auto-resolved to UNC via `resolveToUNC()` for elevated process
5. **COM init** — `CoInitializeEx` called in `setup()` for `IFileOpenDialog`
6. **Polish characters** — use `\xNNNN` with string concatenation: `L"\x017A" L"r\x00F3d\x0142o"`
7. **Label takes `wchar_t*`** — Button, InputField, Select, CheckBox take UTF-8 `char*`
8. **Select.link(&vector)** — links Select to `std::vector<std::string>` for items
9. **CheckBox** — `isChecked()` / `setChecked()`, `onChange(CheckBox*, bool)` callback
10. **Do not delete** components added to SimpleWindow
11. **Thread-safe UI** — use `PostMessage(WM_APP+N)` from worker threads, not direct UI calls
12. **Dark theme** — use CLR_* constants from theme.h
13. **Linked libraries** — gdi32, comctl32, winmm, ole32, shell32 (added by library)
14. **ProgressBar marquee** — `setMarquee(true/false)` for indeterminate progress
15. **/MIR implies /E + /PURGE** — UI disables those checkboxes when Mirror is checked
16. **Dark theme + CheckBox/Select** — Common Controls v6 (from manifest) enables visual styles that ignore `SetTextColor()` for `BS_AUTOCHECKBOX` and `CBS_DROPDOWNLIST`. Use `disableVisualStyles(hwnd)` helper (calls `SetWindowTheme(hwnd, L"", L"")` via dynamically loaded `uxtheme.dll`) to force classic rendering that respects `WM_CTLCOLORBTN`/`WM_CTLCOLORLISTBOX` colors
17. **IFileOpenDialog** — uses COM `IFileOpenDialog` (not `SHBrowseForFolder`). GUIDs defined locally via `DEFINE_GUID` + `#include <initguid.h>` (MinGW lacks `uuid.lib`)
18. **Network drives** — `asInvoker` manifest ensures user-session mapped drives are visible in browse dialogs. `resolveToUNC()` converts drive letters to UNC paths for elevated robocopy (loads `mpr.dll` → `WNetGetConnectionA`)
19. **Admin detection** — `isRunningAsAdmin()` uses `CheckTokenMembership` + `DOMAIN_ALIAS_RID_ADMINS`. Informational only — robocopy always elevated via UAC
20. **INI persistence** — `ConfigManager("robocopy_gui.ini")` saves source, dest_base, threads, retry, checkbox states. `loadSettings()` in `setup()`, `saveSettings()` on copy start and window close
21. **Subfolder dialog** — `askSubfolder(HWND, baseDest)` modal dialog before copy. User types subfolder name → final dest = baseDest + `\\` + name. Cancel aborts copy
22. **Trailing backslash** — paths ending with `\` get doubled before quoting to prevent `\"` escape in robocopy command
23. **Completion sounds** — `playCompletionSound(bool success)` uses `PlaySoundW` with system aliases (`SystemAsterisk` / `SystemHand`). Sounds disabled when shutdown option is enabled. Requires `winmm` (linked automatically)
24. **Shutdown countdown** — `chkShutdown` checkbox + `selShutdownTimeout` select (30/60/120/300s). After successful copy: countdown displayed in `lblStatus`, `btnCancel` repurposed for cancel. Executes `shutdown /s /t 0 /f` via `CreateProcessW`. Errors skip shutdown and play error sound instead
