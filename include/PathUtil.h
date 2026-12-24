#ifndef PATH_UTIL_H
#define PATH_UTIL_H

#include <filesystem>
#include <string>

// Converts between the plain strings used by the engine and real file paths.
// Text is read as UTF-8, which is what the desktop interface provides. On Windows,
// text that is not valid UTF-8 is read in the system code page, as typed in a console.
class PathUtil{
public:
    static std::filesystem::path toPath(const std::string& text);
    static std::string toText(const std::filesystem::path& path);
};

#endif
