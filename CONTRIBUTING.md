# Contributing

Thank you for your interest in contributing!

## How to Contribute

1. Fork the repository
2. Create a feature branch: `git checkout -b feature/my-feature`
3. Make your changes
4. Test: `pio run -e windows_x86`
5. Submit a pull request

## Code Style

- **C++17**, 4 spaces indentation
- Comments and UI text in **Polish**
- Code identifiers in **English**
- Explicit Wide WinAPI: `CreateWindowExW`, `MessageBoxW`, etc.
- No `std::thread` (use `CreateThread`), no `std::to_wstring` (use `jqb_compat::to_wstring`)
- Dark theme colors via `CLR_*` constants from `theme.h`

## License

By contributing, you agree that your contributions will be licensed under the [MIT](LICENSE) license.
