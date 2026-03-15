# RobocopyGUI

Native Windows desktop application providing a graphical interface for **robocopy** file copying with real-time progress tracking and statistics.

![Platform](https://img.shields.io/badge/platform-Windows%2010+-blue)
![Language](https://img.shields.io/badge/language-C%2B%2B17-blue)
![License](https://img.shields.io/badge/license-MIT-green)

## Features

- **Folder Browser** — Modern `IFileOpenDialog` for source/destination selection (supports network drives)
- **Configurable Options** — Threads (`/MT`), retries (`/R`), mirror (`/MIR`), subdirectories (`/E`), junction exclusion (`/XJ`), purge (`/PURGE`)
- **Elevated Execution** — Robocopy runs with admin privileges via UAC (`ShellExecuteEx` + `runas`) with `/ZB` backup mode
- **Real-time Statistics** — Files, directories, size, speed, elapsed time — updated live
- **Log File Tailing** — Rolling 200-line log view, full log saved to file
- **Subfolder Dialog** — Prompted destination subfolder name before each copy
- **Network Drive Support** — Mapped drives auto-converted to UNC paths for elevated process
- **Shutdown Timer** — Optional PC shutdown after copy with configurable countdown
- **Settings Persistence** — All options saved to INI file
- **Dark UI** — Catppuccin Mocha-inspired color theme

## Screenshot

```
┌─ Robocopy GUI ──────────────────────────── 780×750 ┐
│ ▶ ŚCIEŻKI                                          │
│ Źródło: [path                   ] [Przeglądaj...]  │
│ Cel:    [path                   ] [Przeglądaj...]  │
│ ▶ OPCJE KOPIOWANIA                                  │
│ Wątki: [8▼]  Ponowienia: [0▼]                      │
│ ☑ Kopiuj podkatalogi  ☑ Tryb restartowy  ☑ XJ     │
│ ▶ KONTROLA                                          │
│ [Rozpocznij kopiowanie] [Przerwij]  Status: ...    │
│ ═══════════ ProgressBar ═══════════                 │
│ ▶ STATYSTYKI                                        │
│ Pliki: 42  Katalogi: 5  Rozmiar: 1.2 GB  ...      │
│ ▶ LOG ROBOCOPY                                      │
│ ┌──────── robocopy output ──────────────────────┐  │
│ └───────────────────────────────────────────────┘  │
└─────────────────────────────────────────────────────┘
```

## Requirements

- Windows 10 or later (x64)
- [PlatformIO](https://platformio.org/) for building

## Building

```bash
# Build
pio run -e windows_x86

# Build and Run
pio run -e windows_x86 -t upload
```

## Dependencies

| Dependency | Description |
|---|---|
| [JQB_WindowsLib](https://github.com/JAQUBA/JQB_WindowsLib) | C++ Windows UI library (auto-downloaded by PlatformIO) |
| [JQB_MinGW](https://github.com/JAQUBA/JQB_MinGW) | MinGW build platform for PlatformIO |

All dependencies are downloaded automatically during the first build.

## How It Works

1. **Select folders** — Browse for source and base destination
2. **Configure options** — Threads, retries, mirror mode, etc.
3. **Start copy** — Enter subfolder name → UAC prompt → robocopy launches elevated
4. **Monitor progress** — Real-time stats, log tailing, progress bar
5. **Completion** — Sound notification, optional PC shutdown

### Architecture

```
GUI (asInvoker) ──► ShellExecuteEx(runas) ──► robocopy.exe (elevated)
                                                    │
                                              /LOG+:"file.log"
                                                    │
                    FileTailThread ◄── polls log ────┘
                         │
                    PostMessage(WM_APP+N)
                         │
                    CopySubclassProc ──► UI updates
```

- GUI runs at **user level** (mapped network drives visible)
- Robocopy runs **elevated** via UAC (backup mode `/ZB`)
- Mapped drive paths auto-resolved to **UNC** for the elevated process
- Log file tailed in a background thread with throttled UI updates

## Project Structure

```
RobocopyGUI/
├── platformio.ini          # Build configuration
├── resources/
│   ├── app.manifest        # Windows manifest (asInvoker + Common Controls v6)
│   ├── resources.rc        # Application resources (icon, manifest, version info)
│   └── icon.ico            # Application icon
├── scripts/
│   └── set_progname.py     # Reads InternalName from resources/resources.rc for build
├── LICENSE                 # MIT License
└── src/
    ├── main.cpp            # Entry point (setup/loop)
    ├── AppState.h/.cpp     # Global state, copy logic, log tailing
    ├── AppUI.h/.cpp        # UI component creation
    └── theme.h             # Color palette (Catppuccin Mocha)
```

## Configuration

Settings are saved to `robocopy_gui.ini` (auto-created next to the exe):

| Setting | Description | Default |
|---------|-------------|---------|
| `source` | Last used source path | (empty) |
| `dest_base` | Base destination path | (empty) |
| `threads` | Thread count (`/MT:N`) | `2` |
| `retry` | Retry count (`/R:N`) | `0` |
| `copy_subdirs` | Copy subdirectories (`/E`) | `1` |
| `mirror` | Mirror mode (`/MIR`) | `0` |
| `shutdown` | Shutdown PC after copy | `0` |
| `shutdown_timeout` | Shutdown countdown (seconds) | `60` |

## License

MIT — see [LICENSE](LICENSE) for details.
