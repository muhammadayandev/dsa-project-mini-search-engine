# Building Mini Search Engine

Requires MSYS2 UCRT64 in `C:\msys64` with GCC, CMake, Ninja and Qt 6.

Run these in PowerShell or the VS Code terminal, in the project folder:

```powershell
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
```

Use `release` instead of `debug` for an optimised build.

Build output goes to `%LOCALAPPDATA%\MiniSearchEngine\build-debug`, outside the project,
so OneDrive does not sync or lock files while they are being compiled.

## Run the desktop application

```powershell
$env:Path = "C:\msys64\ucrt64\bin;$env:Path"
& "$env:LOCALAPPDATA\MiniSearchEngine\build-release\gui\MiniSearchEngine.exe"
```

It opens the `data` folder of this project. Another folder can be chosen in Settings, or for
one run with `--data <folder>`. If the title bar causes trouble on your PC, start it with
`--native-title-bar`. Settings are kept in `%APPDATA%\MiniSearchEngine`.

## Make a version that runs on any PC

```powershell
cmake --build --preset release --target portable
explorer "$env:LOCALAPPDATA\MiniSearchEngine\build-release\portable"
```

This collects the program, Qt and every other library it needs into a folder and a zip, together
with your documents and the licence texts. Your search history is not included. The packaged
program has its own copy of the documents, so what you add there does not change this project.

At the end the packaged program is started once with MSYS2 hidden, and tries every screen. The
report and pictures of its window are written to `release-check`. That folder can be deleted.

## Run the original console app

Run it from the project folder, because it looks for `data` there:

```powershell
$env:Path = "C:\msys64\ucrt64\bin;$env:Path"
& "$env:LOCALAPPDATA\MiniSearchEngine\build-debug\search_engine_console.exe"
```

## Tests

`tests/golden` holds results recorded from the original, unmodified engine. The `regression`
tests fail if any result, score, order, suggestion or snippet differs from them.
`engine_service` and `gui` test the background service and the real window, without showing it.
Tests work on copies in the system temp folder and never touch `data` or your settings.

## Source folders

| Folder | Purpose |
|---|---|
| `include`, `src` | The search engine. It knows nothing about Qt |
| `gui/service` | Runs the engine on background threads. The only part of the interface that uses it |
| `gui/theme` | Colours, text styles, icons and animation timing |
| `gui/widgets` | Reusable controls |
| `gui/pages` | One class per screen |
| `gui/platform` | Windows-only details |
| `cmake/Package.cmake` | Makes the version that runs on any PC |

## Data files

| File | Purpose |
|---|---|
| `data/index.dat` | Saved index, same format as before |
| `data/index.meta` | Which documents the index was built from. Safe to delete; it is recreated |
| `data/history.txt` | Search history, same format as before |
| `data/doc_list.txt` | Documents in the library, same format as before |
