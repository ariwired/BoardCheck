#include "core/process.hpp"

#include <filesystem>
#include <fstream>
#include <sstream>
#include <thread>

#include "core/temporary.hpp"
#include "core/text.hpp"

#ifdef _WIN32
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/wait.h>
#include <unistd.h>
#include <cerrno>
#include <csignal>
#include <cstring>
#endif

namespace boardcheck {

namespace {

constexpr std::chrono::milliseconds POLLING_INTERVAL{50};

/// Output goes to files. With pipes, a program that writes a lot would block until someone
/// read it, and each stream would need its own thread.
class TemporaryFile {
public:
    TemporaryFile() : path_(uniqueTemporaryPath(".txt")) { std::ofstream create(path_); }
    ~TemporaryFile() {
        std::error_code ignored;
        std::filesystem::remove(path_, ignored);
    }
    TemporaryFile(const TemporaryFile&) = delete;
    TemporaryFile& operator=(const TemporaryFile&) = delete;

    const std::filesystem::path& path() const { return path_; }

    std::string content() const {
        std::ifstream file(path_, std::ios::binary);
        std::ostringstream text;
        text << file.rdbuf();
        return text.str();
    }

private:
    std::filesystem::path path_;
};

#ifdef _WIN32

/// Quotes follow the rules that Windows programs use to split the command line.
std::wstring quoted(const std::wstring& argument) {
    std::wstring text = L"\"";
    std::size_t backslashes = 0;
    for (const wchar_t character : argument) {
        if (character == L'\\') {
            ++backslashes;
            continue;
        }
        const bool isQuote = character == L'"';
        text.append(isQuote ? 2 * backslashes + 1 : backslashes, L'\\');
        backslashes = 0;
        text += character;
    }
    text.append(2 * backslashes, L'\\');
    return text + L"\"";
}

class ChildProcess {
public:
    ChildProcess(const std::vector<std::string>& command, const std::filesystem::path& output,
                 const std::filesystem::path& errors) {
        std::wstring commandLine;
        for (const std::string& argument : command) {
            commandLine += quoted(pathFromUtf8(argument).wstring()) + L" ";
        }
        const HANDLE outputFile = openForWriting(output);
        const HANDLE errorsFile = openForWriting(errors);
        STARTUPINFOW startup{};
        startup.cb = sizeof startup;
        startup.dwFlags = STARTF_USESTDHANDLES;
        startup.hStdOutput = outputFile;
        startup.hStdError = errorsFile;
        const BOOL started = CreateProcessW(nullptr, commandLine.data(), nullptr, nullptr, TRUE,
                                            CREATE_NO_WINDOW, nullptr, nullptr, &startup, &child_);
        CloseHandle(outputFile);
        CloseHandle(errorsFile);
        if (!started) throw ProcessNotStarted("Não consegui abrir " + command.front());
    }
    ~ChildProcess() {
        CloseHandle(child_.hProcess);
        CloseHandle(child_.hThread);
    }
    ChildProcess(const ChildProcess&) = delete;
    ChildProcess& operator=(const ChildProcess&) = delete;

    std::optional<long> exitCode() {
        if (WaitForSingleObject(child_.hProcess, 0) != WAIT_OBJECT_0) return std::nullopt;
        DWORD code = 0;
        GetExitCodeProcess(child_.hProcess, &code);
        return static_cast<long>(code);
    }

    void kill() { TerminateProcess(child_.hProcess, 1); }

private:
    static HANDLE openForWriting(const std::filesystem::path& path) {
        SECURITY_ATTRIBUTES inheritable{sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE};
        return CreateFileW(path.c_str(), GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
                           &inheritable, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    }

    PROCESS_INFORMATION child_{};
};

#else

constexpr int COMMAND_NOT_FOUND = 127;
constexpr int SIGNAL_EXIT_CODE_BASE = 128;

class ChildProcess {
public:
    ChildProcess(const std::vector<std::string>& command, const std::filesystem::path& output,
                 const std::filesystem::path& errors)
        : name_(command.front()) {
        std::vector<char*> arguments;
        for (const std::string& argument : command) {
            arguments.push_back(const_cast<char*>(argument.c_str()));
        }
        arguments.push_back(nullptr);

        id_ = fork();
        if (id_ < 0) throw ProcessNotStarted("Não consegui abrir " + name_);
        if (id_ == 0) {
            redirect(output, STDOUT_FILENO);
            redirect(errors, STDERR_FILENO);
            execvp(arguments[0], arguments.data());
            _exit(COMMAND_NOT_FOUND);
        }
    }

    std::optional<long> exitCode() {
        int status = 0;
        if (waitpid(id_, &status, WNOHANG) != id_) return std::nullopt;
        if (WIFSIGNALED(status)) return SIGNAL_EXIT_CODE_BASE + WTERMSIG(status);
        if (WEXITSTATUS(status) == COMMAND_NOT_FOUND) {
            throw ProcessNotStarted("Não consegui abrir " + name_);
        }
        return WEXITSTATUS(status);
    }

    void kill() {
        ::kill(id_, SIGKILL);
        waitpid(id_, nullptr, 0);
    }

private:
    static void redirect(const std::filesystem::path& path, int stream) {
        dup2(open(path.c_str(), O_WRONLY | O_TRUNC), stream);
    }

    std::string name_;
    pid_t id_ = -1;
};

#endif

}

ProcessResult runProcess(const std::vector<std::string>& command, std::chrono::seconds timeout,
                         std::stop_token stop) {
    const TemporaryFile output, errors;
    ChildProcess child(command, output.path(), errors.path());

    const auto deadline = std::chrono::steady_clock::now() + timeout;
    std::optional<long> exitCode;
    while (!(exitCode = child.exitCode())) {
        if (stop.stop_requested() || std::chrono::steady_clock::now() > deadline) {
            child.kill();
            break;
        }
        std::this_thread::sleep_for(POLLING_INTERVAL);
    }
    return {exitCode, output.content(), errors.content()};
}

}
