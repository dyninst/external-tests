// Tests the name a function gets when the parser finds it by following a
// call, not from the symbol table.
//
//   discovered_names_test             run both scenarios
//   discovered_names_test ordinary    parse libasm.so as usual
//   discovered_names_test excluded    exclude libasm.so from analysis
//
// libasm.so is hand-written assembly.  asm_entry has a function symbol.  It
// calls two functions that don't: one has a plain label, the other no symbol
// at all.  The parser finds both by following asm_entry's calls and names
// each targ<address>.
//
// In an excluded library, the plain label is the only name the first function
// has, so it should take that name.  In an ordinary parse nothing should
// change: both keep their targ names.

#include "BPatch.h"
#include "BPatch_binaryEdit.h"
#include "BPatch_image.h"
#include "BPatch_function.h"
#include "BPatch_point.h"

#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#ifndef ARTIFACT_DIR
#define ARTIFACT_DIR "."
#endif


enum ExitCode : int
{
    Pass = 0,
    Fail = 1,        // a check failed
    SetupError = 2   // a bad argument, or the binaries didn't open
};


// Arguments to openBinary and findFunction.
constexpr bool openDependencies{true};
constexpr bool showError{false};


struct Tally
{
    int checks{0};
    int failures{0};

    void check(bool ok, const std::string &what)
    {
        checks++;
        if (!ok)
            failures++;
        std::printf("    %s  %s\n", ok ? "ok  " : "FAIL", what.c_str());
    }
};


// The names asm_entry's call sites report for their callees.
static std::vector<std::string> calleeNames(BPatch_function *entry)
{
    std::vector<std::string> names;
    std::vector<BPatch_point *> *points{entry->findPoint(BPatch_subroutine)};
    if (points == nullptr)
        return names;

    for (auto *point : *points)  {
        BPatch_function *callee{point->getCalledFunction()};
        if (callee == nullptr)  {
            names.push_back("(none)");
            continue;
        }
        char buf[256];
        callee->getName(buf, sizeof buf);
        names.push_back(buf);
    }
    return names;
}


static int countNamed(const std::vector<std::string> &names,
                      const std::string &want)
{
    int n{0};
    for (auto const &name : names)  {
        if (name == want)
            n++;
    }
    return n;
}


// How many have a name the parser made up: targ<address>.
static int countTarg(const std::vector<std::string> &names)
{
    int n{0};
    for (auto const &name : names)  {
        if (name.compare(0, 4, "targ") == 0)
            n++;
    }
    return n;
}


// Returns false if the binaries didn't open; the checks go in `t`.
static bool runScenario(Tally &t, bool excluded)
{
    std::printf("-- %s\n", excluded ? "excluded" : "ordinary");

    BPatch bpatch;
    if (excluded)
        bpatch.addAnalysisExcludePattern("libasm.so*");

    std::string mutatee{std::string(ARTIFACT_DIR) + "/mutatee"};
    BPatch_binaryEdit *be{bpatch.openBinary(mutatee.c_str(), openDependencies)};
    if (be == nullptr)  {
        std::fprintf(stderr, "openBinary(%s) failed\n", mutatee.c_str());
        return false;
    }

    // In an excluded library, this lookup is what parses asm_entry and the
    // functions it calls.
    BPatch_image *img{be->getImage()};
    std::vector<BPatch_function *> entries;
    img->findFunction("asm_entry", entries, showError);
    if (entries.size() != 1)  {
        std::fprintf(stderr, "found %zu functions named asm_entry, not 1\n",
                     entries.size());
        return false;
    }

    std::vector<std::string> callees{calleeNames(entries[0])};
    std::printf("  asm_entry's callees ->");
    for (auto const &name : callees)
        std::printf(" %s", name.c_str());
    std::printf("\n");

    t.check(callees.size() == 2, "asm_entry has two call sites");
    if (excluded)  {
        t.check(countNamed(callees, "labelled_helper") == 1,
                "excluded: the labelled callee takes its label's name");
        t.check(countTarg(callees) == 1,
                "excluded: the unlabelled callee keeps its targ name");
    }  else  {
        t.check(countNamed(callees, "labelled_helper") == 0,
                "ordinary: the labelled callee isn't renamed");
        t.check(countTarg(callees) == 2,
                "ordinary: both callees keep their targ names");
    }
    return true;
}


// Runs one scenario in a child process and returns its exit code.  Each
// scenario needs a process of its own: Dyninst uses the first BPatch made in
// a process, so exclusions added to a second one are never seen.
static int runInChild(const std::string &self, const char *scenario)
{
    pid_t pid{fork()};
    if (pid < 0)  {
        std::fprintf(stderr, "fork failed\n");
        return SetupError;
    }
    if (pid == 0)  {
        const char *args[]{self.c_str(), scenario, nullptr};
        execv(self.c_str(), const_cast<char *const *>(args));
        std::fprintf(stderr, "exec of %s failed\n", self.c_str());
        _exit(SetupError);
    }
    int status{0};
    if (waitpid(pid, &status, 0) < 0 || !WIFEXITED(status))
        return SetupError;
    return WEXITSTATUS(status);
}


// Dyninst finds a dependency in the current directory or on
// LD_LIBRARY_PATH, but not through the mutatee's RUNPATH.  Put this
// directory on the path so the test also runs from elsewhere.
static void putArtifactDirOnLibraryPath()
{
    std::string path{ARTIFACT_DIR};
    const char *existing{getenv("LD_LIBRARY_PATH")};
    if (existing != nullptr && *existing != '\0')  {
        path += ":";
        path += existing;
    }
    setenv("LD_LIBRARY_PATH", path.c_str(), 1);
}


int main(int argc, char **argv)
{
    std::string arg{argc == 2 ? argv[1] : ""};
    if (argc > 2 || (argc == 2 && arg != "ordinary" && arg != "excluded"))  {
        std::fprintf(stderr, "usage: %s [ordinary|excluded]\n", argv[0]);
        return SetupError;
    }

    putArtifactDirOnLibraryPath();

    // One scenario: run it here.
    if (argc == 2)  {
        Tally t;
        bool setupOk{runScenario(t, arg == "excluded")};
        const char *result{!setupOk ? "SETUP ERROR"
                           : t.failures != 0 ? "FAILURES" : "ALL PASS"};
        std::printf("%s: %d of %d checks failed\n", result, t.failures,
                    t.checks);
        if (!setupOk)
            return SetupError;
        return t.failures == 0 ? Pass : Fail;
    }

    // Both: one child process each, and the worst exit code.
    std::string self{argv[0]};
    if (self.find('/') == std::string::npos)
        self = "./" + self;
    int worst{Pass};
    for (const char *scenario : {"ordinary", "excluded"})  {
        int code{runInChild(self, scenario)};
        if (code == SetupError || (code != Pass && worst == Pass))
            worst = code;
    }
    return worst;
}
