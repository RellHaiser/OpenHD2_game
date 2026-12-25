// The crash report (src/game/crash_report.cpp). CMakeLists.txt builds it, ctest runs it; exit code 0 = passed.
//
// Everywhere: ReportLine's formats, above all a 64-bit value before a string.
//
// On Windows it runs itself as a child that writes through a null pointer, and reads the report the exception filter
// appended to <exe>.RPT: with the .pdb beside the executable, the call stack names the faulting function, its file and
// its line, and in a 64-bit build the values of each frame's parameters and locals are the frame's own.
// (tools/harness/script_module/crash_test.cpp tests the rest of the filter, in 32-bit builds.)
//
// Off Windows it tests the signal handler: it runs itself as a child that really crashes, three ways (a write through a null pointer, abort(), a stack
// overflow, which the handler reports from its own stack), and reads the report the child appended to <exe>.RPT
// beside the executable: the original's frame, the signal as a Windows exception, the registers, the call stack
// starting in the faulting function, and OnFatalError's ending. (Not in MinGW's LS3D_FORCE_POSIX check build, which has
// no signal handler.)
#include "common/win_shim.h"

#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "game/crash_report.h"
#include "game/game_texts.h"
#include "game/pending.h"
#include "ls3d/igraph.h"

uint32_t g_gameRole = 7;
extern "C" uint32_t GetEngineVersion() { return 1234; }
extern "C" void dbgPrintf2(const char *, ...) {}

#if !LS3D_POSIX
// The crash report dialog's text (CrashReportProc, not run here).
C_GameTexts g_texts;
C_str C_GameTexts::Get(int) const { return C_str(); }
#elif !defined(_WIN32)
#include <csignal>
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace {

int g_checks = 0;
int g_failures = 0;

void Check(bool ok, const char *what, const std::string &report)
{
    ++g_checks;
    if (!ok) {
        ++g_failures;
        std::printf("FAILED: %s\n", what);
        if (!report.empty())
            std::printf("---- the report ----\n%s\n--------------------\n", report.c_str());
    }
}

// The formats the report uses: each value is taken whole, so that what follows it is not read from its place.
void TestFormats()
{
    const unsigned long long pc = 0x00007FF612345678ull;
    ClearCrashReport();
    ReportLine("  [0x%016llX] %s()+0x%llX[line:%i]  (%s, %s)\n", pc, "Function", 0x123456789ull, 42, "file.cpp", "game.exe");
    Check(!std::strcmp(CrashReportText(), "  [0x00007FF612345678] Function()+0x123456789[line:42]  (file.cpp, game.exe)\n"),
          "formats: a call stack's line", CrashReportText());
    ClearCrashReport();
    ReportLine("\t[%c,%016llx] %-20s = %016llx\n", 'P', pc, "local", 0xFEDCBA9876543210ull);
    Check(!std::strcmp(CrashReportText(), "\t[P,00007ff612345678] local                = fedcba9876543210\n"),
          "formats: a local variable's line", CrashReportText());
    // Two paths longer than wvsprintfA's 1024 characters together, whole; more than ReportLine's own buffer, cut to it.
    const std::string path(800, 'p');
    ClearCrashReport();
    ReportLine("%s, %s\n", path.c_str(), path.c_str());
    Check(path + ", " + path + "\n" == CrashReportText(), "formats: a long line", "");
    ClearCrashReport();
    ReportLine("%s", std::string(0x5000, 'x').c_str());
    Check(std::string(0x4000 - 1, 'x') == CrashReportText(), "formats: a line longer than the buffer", "");
    ClearCrashReport();
}

}  // namespace

#if LS3D_POSIX && defined(_WIN32)
int main()
{
    TestFormats();
    std::printf("test_crash_report: %d checks, %d failed (the signal handler is the POSIX systems': skipped)\n", g_checks, g_failures);
    return g_failures ? 1 : 0;
}
#else

namespace {

bool Has(const std::string &text, const char *part) { return text.find(part) != std::string::npos; }

std::string ReadAll(const std::string &path)
{
    std::string text;
    if (FILE *file = std::fopen(path.c_str(), "rb")) {
        char block[4096];
        size_t got;
        while ((got = std::fread(block, 1, sizeof(block), file)) != 0)
            text.append(block, got);
        std::fclose(file);
    }
    return text;
}

#if LS3D_POSIX
// The executable's path as the file system's, and its report's.
std::string ExePath()
{
    char path[4096];
    const DWORD length = GetModuleFileNameA(nullptr, path, sizeof(path));
    std::string exe(path, length);
    for (char &c : exe)
        if (c == '\\')
            c = '/';
    return exe;
}
#endif

}  // namespace

#if !LS3D_POSIX

// (Read at run time, so that the compiler does not see the null pointer.)
volatile int *volatile g_crashTarget = nullptr;

// (In an optimised build `written` is in a register a call does not keep: only the faulting function's can be read.)
__declspec(noinline) void TestCrashWriteNull(volatile int *target, int written)
{
    *target = written;
}

// Calls itself `depth` times first: each frame has its own values, `onStack` in memory and `kept` (in an optimised build)
// in a register the calls keep. (Something after the call: a tail call would leave this function out of the stack.)
__declspec(noinline) int TestCrashCaller(int depth, int kept)
{
    volatile int onStack = kept + 0x1000;
    if (depth > 0)
        return TestCrashCaller(depth - 1, kept + 1) + onStack + kept;
    TestCrashWriteNull(g_crashTarget, 0x1234567);
    return *g_crashTarget + onStack + kept;
}

#if !defined(_M_IX86)
// A variable's value in the report's frame that starts at `frame`: "" when it is not listed there.
std::string ValueOf(const std::string &report, size_t frame, const char *name)
{
    if (frame == std::string::npos)
        return "";
    const std::string variables = report.substr(frame, report.find("\n  [0x", frame) - frame);
    const size_t at = variables.find("] " + std::string(name) + " ");
    const size_t value = at == std::string::npos ? at : variables.find(" = ", at);
    if (value == std::string::npos)
        return "";
    return variables.substr(value + 3, variables.find_first_of("\r\n", value) - value - 3);
}
#endif

int main(int argc, char **argv)
{
    if (argc == 2 && !std::strcmp(argv[1], "child")) {
        SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
        g_fatalErrorHandler = OnFatalError;
        return TestCrashCaller(2, 0x500);
    }
    TestFormats();

    char exe[MAX_PATH];
    GetModuleFileNameA(nullptr, exe, sizeof(exe));
    std::string path = exe;
    path.replace(path.find_last_of('.') + 1, std::string::npos, "RPT");
    std::remove(path.c_str());
    std::string command = "\"" + std::string(exe) + "\" child";
    STARTUPINFOA startup = {};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process = {};
    DWORD code = 0;
    if (CreateProcessA(nullptr, &command[0], nullptr, nullptr, FALSE, 0, nullptr, nullptr, &startup, &process)) {
        if (WaitForSingleObject(process.hProcess, 60000) != WAIT_OBJECT_0)
            TerminateProcess(process.hProcess, 1);
        GetExitCodeProcess(process.hProcess, &code);
        CloseHandle(process.hThread);
        CloseHandle(process.hProcess);
    }
    const std::string report = ReadAll(path);
    Check(code == 0xC0000005, "null: the child ends by its access violation", "");
    Check(Has(report, "Exception code: C0000005 ACCESS_VIOLATION"), "null: the exception", report);
    Check(Has(report, "RELEASE - SINGLEPLAYER"), "null: the report is finished", report);
    // The fault's address, the registers' and the call stack's first are one, in all the digits of a pointer.
#if defined(_M_IX86)
    const char *const pcLabel = "[CS:EIP=";
    const size_t pcSkip = 13, digits = 8;               // (past "[CS:EIP=0023:")
#else
    const char *const pcLabel = "[PC=";
    const size_t pcSkip = 4, digits = 16;
#endif
    const size_t at = report.find(pcLabel);
    const std::string pc = at == std::string::npos ? "?" : report.substr(at + pcSkip, digits);
    Check(Has(report, ("Fault address:  " + pc + " 01:").c_str()), "null: the fault's address", report);
    const size_t stack = report.find("Call stack:");
    const size_t first = report.find("  [0x" + pc + "] TestCrashWriteNull()+0x", stack == std::string::npos ? 0 : stack);
    Check(stack != std::string::npos && first != std::string::npos, "null: the first frame is the faulting function's", report);
    // Its line ends in the line's number, the source file and the module.
    const std::string frame = first == std::string::npos ? "" : report.substr(first, report.find_first_of("\r\n", first) - first);
    Check(Has(frame, "[line:") && !Has(frame, "[line:?") && Has(frame, "test_crash_report.cpp, ") && Has(frame, exe),
          "null: the first frame's line, file and module", report);
    Check(first != std::string::npos && report.find("] TestCrashCaller()+0x", first) != std::string::npos,
          "null: its caller follows", report);
#if !defined(_M_IX86)
    // The frames' variables: a parameter of the faulting function, then each caller's own, not the fault's.
    Check(ValueOf(report, first, "written") == "0000000001234567", "null: the faulting function's parameter", report);
    size_t caller = first;
    for (int kept = 0x502; kept >= 0x500; --kept) {
        caller = report.find("] TestCrashCaller()+0x", caller == std::string::npos ? 0 : caller + 1);
        char expected[2][17];
        std::snprintf(expected[0], sizeof(expected[0]), "%016x", kept);
        std::snprintf(expected[1], sizeof(expected[1]), "%016x", kept + 0x1000);
        Check(ValueOf(report, caller, "kept") == expected[0], "null: a calling function's parameter", report);
        Check(ValueOf(report, caller, "onStack") == expected[1], "null: a calling function's local variable", report);
    }
#endif
    std::remove(path.c_str());

    std::printf("test_crash_report: %d checks, %d failed\n", g_checks, g_failures);
    return g_failures ? 1 : 0;
}
#else

// (Exported, with -rdynamic: the report names them. The target is read at run time, so that Clang does not make a
// copy of the function for a null argument, which it names TestCrashWriteNull.specialized.1 and does not export.)
volatile int *volatile g_crashTarget = nullptr;

extern "C" __attribute__((noinline)) void TestCrashWriteNull(volatile int *target)
{
    *target = 0x1234;
}

extern "C" __attribute__((noinline)) int TestCrashRecurse(int depth)
{
    volatile char pad[512];
    pad[0] = static_cast<char>(depth);
    return TestCrashRecurse(depth + 1) + pad[0];
}

namespace {

int Child(const char *kind)
{
    g_fatalErrorHandler = OnFatalError;
    if (!std::strcmp(kind, "null"))
        TestCrashWriteNull(g_crashTarget);
    else if (!std::strcmp(kind, "abort"))
        std::abort();
    else if (!std::strcmp(kind, "overflow"))
        return TestCrashRecurse(0);
    return 3;   // (not reached)
}

// Runs the child; its report, and the signal that ended it (0: none).
std::string RunChild(const std::string &exe, const char *kind, int *signal)
{
    const std::string report = exe + ".RPT";
    std::remove(report.c_str());
    *signal = 0;
    const pid_t pid = fork();
    if (pid == 0) {
        execl(exe.c_str(), exe.c_str(), "child", kind, static_cast<char *>(nullptr));
        _exit(127);
    }
    int status = 0;
    waitpid(pid, &status, 0);
    if (WIFSIGNALED(status))
        *signal = WTERMSIG(status);
    return ReadAll(report);
}

// The parts every report has.
void CheckFrame(const char *kind, const std::string &report)
{
    const std::string what = std::string(kind) + ": ";
    Check(!report.empty(), (what + "the report is written to <exe>.RPT").c_str(), report);
    Check(Has(report, "C_ExceptionHandler::UnhandledExceptionFilter() : exception raised"),
          (what + "the original's first line").c_str(), report);
    Check(Has(report, "Machine: \"") && Has(report, "LS3DVer: 1234") && Has(report, "BuildID: [Aug 18 2004 16:38:15]"),
          (what + "the machine, the engine and the build").c_str(), report);
    Check(Has(report, "Fault address:  ") && Has(report, " 00:"), (what + "the fault's address in its module").c_str(),
          report);
    Check(Has(report, "[PC=") && !Has(report, "[PC=0000000000000000]"), (what + "the registers").c_str(), report);
    Check(Has(report, "\nCall stack:\n  [0x"), (what + "the call stack").c_str(), report);
    Check(Has(report, "RELEASE - SINGLEPLAYER"), (what + "OnFatalError's ending").c_str(), report);
}

}  // namespace

int main(int argc, char **argv)
{
    if (argc == 3 && !std::strcmp(argv[1], "child"))
        return Child(argv[2]);
    TestFormats();

    const std::string exe = ExePath();
    const std::string name = exe.substr(exe.find_last_of('/') + 1);
    int signal = 0;

    std::string report = RunChild(exe, "null", &signal);
    CheckFrame("null", report);
    Check(signal == SIGSEGV || signal == SIGBUS, "null: the child ends by its signal", "");
    Check(Has(report, "Exception code: C0000005 ACCESS_VIOLATION"), "null: the signal as Windows' exception", report);
    Check(Has(report, ("Signal: " + std::to_string(signal) + " (").c_str()), "null: the signal itself", report);
    // The call stack starts in the faulting function, then its caller, the child's.
    const size_t stack = report.find("Call stack:");
    const size_t first = report.find("TestCrashWriteNull", stack == std::string::npos ? 0 : stack);
    Check(stack != std::string::npos && first != std::string::npos && report.find("\n", stack + 12) > first,
          "null: the first frame is the faulting function's", report);
    // (By its file name: macOS gives the module's real path, /private/var/... for /var/...)
    Check(Has(report, ("/" + name + "+0x").c_str()), "null: the frames' module and offset", report);

    report = RunChild(exe, "abort", &signal);
    CheckFrame("abort", report);
    Check(signal == SIGABRT, "abort: the child ends by SIGABRT", "");
    Check(Has(report, "Exception code: 40000015 FATAL_APP_EXIT"), "abort: the signal as Windows' exception", report);

    report = RunChild(exe, "overflow", &signal);
    CheckFrame("overflow", report);
    Check(signal == SIGSEGV || signal == SIGBUS, "overflow: the child ends by its signal", "");
    Check(Has(report, "TestCrashRecurse"), "overflow: reported from the handler's own stack", report);

    // Nothing named with the path's backslashes in the working folder (the report's path is the file system's; an
    // executable without an extension gets .RPT added).
    std::string backslashed = exe;
    for (char &c : backslashed)
        if (c == '/')
            c = '\\';
    Check(access(backslashed.c_str(), F_OK) != 0 && access((backslashed + ".RPT").c_str(), F_OK) != 0,
          "no file named with backslashes", "");
    std::remove((exe + ".RPT").c_str());

    std::printf("test_crash_report: %d checks, %d failed (%s)\n", g_checks, g_failures, name.c_str());
    return g_failures ? 1 : 0;
}
#endif
#endif
