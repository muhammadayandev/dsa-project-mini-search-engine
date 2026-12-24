# Mini Search Engine: a DSA Project in C++ with a Desktop GUI

A **data structures and algorithms (DSA) project** that builds a working **search engine in C++17**. It indexes text documents with a hash table, suggests words with a trie, ranks results with a max heap, and presents everything in a modern Qt 6 desktop app for Windows.

If you are looking for **DSA project ideas**, this one puts five classic data structures to work in one real program.

![Mini Search Engine showing ranked search results with highlighted words and a document preview](docs/images/search-results.png)

## Features

- **Live suggestions** while you type, from a trie
- **Boolean search** with `AND` and `OR`
- **Exact phrase search** with quotes, such as `"inverted index"`
- **Ranked results** using term frequency and inverse document frequency (TF-IDF)
- **Highlighted matches** in the results and in the document preview
- **Sorting and filtering** of results
- **Document library** with drag and drop for `.txt` files
- **Search history** with undo
- **Statistics** about the words in the index
- **Light and dark mode**
- The original **console version** is included too

## Data structures used

| Data structure | What it does here | Source |
|---|---|---|
| Hash table (separate chaining) | Stores the inverted index: word → documents | [HashTable.cpp](src/HashTable.cpp) |
| Linked list | Holds the posting list of each word: document, frequency, positions | [PostingList.cpp](src/PostingList.cpp) |
| Trie (prefix tree) | Finds the words that start with what you typed | [Trie.cpp](src/Trie.cpp) |
| Max heap | Returns the best matching documents first | [MaxHeap.cpp](src/MaxHeap.cpp) |
| Stack | Keeps the search history, newest first | [HistoryStack.cpp](src/HistoryStack.cpp) |

All five are written by hand in this project instead of using the ready-made containers for them.

## How the search engine works

1. **Read:** each document is split into lower-case words.
2. **Index:** every word goes into the hash table, with its documents and positions in a linked list.
3. **Search:** `AND` keeps documents with every word, `OR` keeps documents with any of them, and a phrase compares word positions.
4. **Rank:** each document gets a TF-IDF score, and the max heap returns the highest scores first.

The index is saved to disk, so the next start doesn't have to build it again.

## Screenshots

| Search | Document library |
|---|---|
| ![Search engine home screen with a search field and document cards](docs/images/search-home.png) | ![Document library with word counts and a reading pane](docs/images/document-library.png) |

| Statistics | Dark mode |
|---|---|
| ![Statistics of the inverted index with the most frequent words](docs/images/index-statistics.png) | ![Search results in dark mode](docs/images/dark-mode.png) |

## Download and run

1. Open the **Releases** page of this repository and download the `.zip` file.
2. Extract it and start `MiniSearchEngine.exe`. Nothing needs to be installed.

The app isn't digitally signed, so Windows may show a warning the first time.

## Build from source

You need Windows with [MSYS2](https://www.msys2.org) installed in `C:\msys64`. Install the tools in the **MSYS2 UCRT64** terminal:

```bash
pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-qt6-base
```

Then, in PowerShell in the project folder:

```powershell
$env:Path = "C:\msys64\ucrt64\bin;$env:Path"
cmake --preset release
cmake --build --preset release
ctest --preset release
& "$env:LOCALAPPDATA\MiniSearchEngine\build-release\gui\MiniSearchEngine.exe"
```

More detail, including the console version, is in [docs/BUILD.md](docs/BUILD.md).

## Project structure

| Folder | Contents |
|---|---|
| `include`, `src` | The search engine in plain C++17, without Qt |
| `gui` | The Qt 6 desktop app |
| `tests` | Tests for the engine, the background service and the window |
| `data` | Sample documents |

## Built with

C++17, Qt 6 Widgets, CMake, Ninja and GCC. The interface uses the [Inter](https://rsms.me/inter/) typeface.

---

If this project helped you, consider giving it a star.
