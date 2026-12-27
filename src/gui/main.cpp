#include <filesystem>

#include <FL/Fl.H>

#include "core/text.hpp"
#include "gui/main_window.hpp"

#ifdef _WIN32
#include <windows.h>
#endif

namespace {

/// BoardCheck is portable: everything it needs is in the program's folder.
std::filesystem::path programFolder() {
#ifdef _WIN32
    wchar_t path[32768];
    GetModuleFileNameW(nullptr, path, static_cast<DWORD>(std::size(path)));
    return std::filesystem::path(path).parent_path();
#else
    return std::filesystem::read_symlink("/proc/self/exe").parent_path();
#endif
}

}

/// Opens the files given on the command line or dropped on the program's icon. Fl::lock() is what
/// lets the test's thread talk to the window.
int main(int count, char** arguments) {
    Fl::lock();
    boardcheck::gui::applyTheme();
    boardcheck::gui::MainWindow window(programFolder());
    window.show();

    Fl::args_to_utf8(count, arguments);
    for (int index = 1; index < count; ++index) {
        window.openFile(boardcheck::pathFromUtf8(arguments[index]));
    }
    return Fl::run();
}
