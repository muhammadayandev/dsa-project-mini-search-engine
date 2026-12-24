#ifndef SELF_CHECK_H
#define SELF_CHECK_H

#include <QString>

// Starts the real window, uses every screen once and writes down what happened. The
// packaging command runs it, to prove that the packaged program works on its own.
// It works on a temporary copy of the library and never touches settings or history.
class SelfCheck{
public:
    // Writes report.txt and pictures of the window into reportFolder. Returns the exit code.
    static int run(const QString& libraryFolder, const QString& reportFolder, bool blendedTitleBar);
};

#endif
