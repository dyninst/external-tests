// Tests which functions a by-name lookup reports for a name the executable
// imports rather than defines.
//
//   plt_stub_test            run both scenarios
//   plt_stub_test no-deps    open the executable alone
//   plt_stub_test deps       open it with its dependencies
//
// The executable calls plt_target through a PLT stub, and libdef.so defines
// it.  A stub isn't instrumentable, so a lookup should report it only when
// the caller passes incUninstrumentable.
//
// Functions are told apart by the object that holds them, not by name: a
// library function can report a different alias from run to run.

#include "BPatch.h"
#include "BPatch_binaryEdit.h"
#include "BPatch_image.h"
#include "BPatch_object.h"
#include "BPatch_module.h"
#include "BPatch_function.h"

#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#ifndef ARTIFACT_DIR
#define ARTIFACT_DIR "."
#endif


enum ExitCode : int
{
    Pass = 0,
    Fail = 1,        // a check failed
    SetupError = 2   // a bad argument, or the binaries didn't open
};


// findFunction's positional flags.
constexpr bool showError{false};
constexpr bool caseSensitive{true};
constexpr bool noRegex{true};

// Values for incUninstrumentable.
constexpr bool flagSet{true};
constexpr bool flagClear{false};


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


// What a lookup found: the object that holds it, and whether it can be
// instrumented.
struct Found
{
    std::string object;
    bool instrumentable{false};
};


static std::string baseName(const std::string &path)
{
    size_t slash{path.rfind('/')};
    return slash == std::string::npos ? path : path.substr(slash + 1);
}


static std::vector<Found> describe(const std::vector<BPatch_function *> &funcs)
{
    std::vector<Found> all;
    for (auto *func : funcs)  {
        Found found;
        found.instrumentable = func->isInstrumentable();
        BPatch_module *mod{func->getModule()};
        BPatch_object *obj{mod ? mod->getObject() : nullptr};
        if (obj != nullptr)
            found.object = baseName(obj->pathName());
        all.push_back(found);
    }
    return all;
}


// How many came from an object whose name contains `what`.
static int countFrom(const std::vector<Found> &found, const std::string &what)
{
    int n{0};
    for (auto const &f : found)  {
        if (f.object.find(what) != std::string::npos)
            n++;
    }
    return n;
}


static std::string render(const std::vector<Found> &found)
{
    if (found.empty())
        return "nothing";
    std::string s;
    for (auto const &f : found)  {
        if (!s.empty())
            s += ", ";
        s += f.object;
        s += f.instrumentable ? " (instrumentable)" : " (uninstrumentable)";
    }
    return s;
}


// Whatever came from the executable must be uninstrumentable: it can only
// be the stub.
static bool stubsAreUninstrumentable(const std::vector<Found> &found)
{
    for (auto const &f : found)  {
        if (f.object.find("mutatee") != std::string::npos && f.instrumentable)
            return false;
    }
    return true;
}


static std::vector<Found> lookupInImage(BPatch_image *img, const char *name,
                                        bool incUninstrumentable)
{
    std::vector<BPatch_function *> funcs;
    img->findFunction(name, funcs, showError, caseSensitive,
                      incUninstrumentable);
    return describe(funcs);
}


static std::vector<Found> lookupInObject(BPatch_object *obj, const char *name,
                                         bool incUninstrumentable)
{
    std::vector<BPatch_function *> funcs;
    obj->findFunction(name, funcs, showError, caseSensitive,
                      incUninstrumentable, noRegex);
    return describe(funcs);
}


// Which module holds the stub isn't something to test, so ask every module
// of the object and take the union.
static std::vector<Found> lookupInModules(BPatch_object *obj, const char *name,
                                          bool incUninstrumentable)
{
    std::vector<BPatch_module *> mods;
    obj->modules(mods);

    std::vector<BPatch_function *> funcs;
    for (auto *mod : mods)  {
        mod->findFunction(name, funcs, showError, caseSensitive,
                          incUninstrumentable, noRegex);
    }
    return describe(funcs);
}


static BPatch_object *objectNamed(BPatch_image *img, const std::string &what)
{
    std::vector<BPatch_object *> objects;
    img->getObjects(objects);
    for (auto *obj : objects)  {
        if (baseName(obj->pathName()).find(what) != std::string::npos)
            return obj;
    }
    return nullptr;
}


// Every lookup of the imported name.
static void checkImportedName(Tally &t, BPatch_image *img, BPatch_object *exe,
                              bool deps)
{
    const char *name{"plt_target"};

    auto imageOn = lookupInImage(img, name, flagSet);
    auto imageOff = lookupInImage(img, name, flagClear);
    std::printf("  image   flag set   -> %s\n", render(imageOn).c_str());
    std::printf("  image   flag clear -> %s\n", render(imageOff).c_str());

    t.check(countFrom(imageOn, "mutatee") == 1,
            "image, flag set: reports the stub");
    t.check(stubsAreUninstrumentable(imageOn),
            "image, flag set: the stub is uninstrumentable");
    t.check(countFrom(imageOff, "mutatee") == 0,
            "image, flag clear: reports no stub");
    if (deps)  {
        t.check(countFrom(imageOn, "libdef") == 1,
                "image, flag set: also reports the definition");
        t.check(imageOff.size() == 1 && countFrom(imageOff, "libdef") == 1,
                "image, flag clear: reports the definition and nothing else");
    }  else  {
        t.check(imageOn.size() == 1,
                "image, flag set: the stub is all there is");
        t.check(imageOff.empty(),
                "image, flag clear: reports nothing");
    }

    // The executable alone: it imports the name, so only the stub can be
    // found there.
    struct Probe
    {
        std::string label;
        std::vector<Found> (*lookup)(BPatch_object *, const char *, bool);
    };
    const Probe probes[]{ { "modules", lookupInModules },
                          { "object", lookupInObject } };
    for (auto const &probe : probes)  {
        auto on = probe.lookup(exe, name, flagSet);
        auto off = probe.lookup(exe, name, flagClear);
        std::printf("  %-7s flag set   -> %s\n", probe.label.c_str(),
                    render(on).c_str());
        std::printf("  %-7s flag clear -> %s\n", probe.label.c_str(),
                    render(off).c_str());

        t.check(on.size() == 1 && countFrom(on, "mutatee") == 1,
                probe.label + ", flag set: reports the stub, and only it");
        t.check(stubsAreUninstrumentable(on),
                probe.label + ", flag set: the stub is uninstrumentable");
        t.check(off.empty(),
                probe.label + ", flag clear: reports nothing");
    }
}


// The control: a name the executable defines, so it has no stub.  The
// lookup must find it with the flag set or clear.  Without this, a lookup
// that found nothing at all would pass the "reports no stub" checks.
static void checkDefinedName(Tally &t, BPatch_image *img, BPatch_object *exe)
{
    const char *name{"local_only"};

    for (bool flag : { flagClear, flagSet })  {
        auto fromImage = lookupInImage(img, name, flag);
        auto fromObject = lookupInObject(exe, name, flag);
        std::string when{flag ? "flag set" : "flag clear"};
        std::printf("  control %-10s -> image %s / object %s\n", when.c_str(),
                    render(fromImage).c_str(), render(fromObject).c_str());

        t.check(fromImage.size() == 1 && countFrom(fromImage, "mutatee") == 1
                    && fromImage[0].instrumentable,
                "control, image, " + when + ": finds the definition");
        t.check(fromObject.size() == 1 && fromObject[0].instrumentable,
                "control, object, " + when + ": finds the definition");
    }
}


// Returns false if the binaries didn't open; the checks go in `t`.
static bool runScenario(Tally &t, bool deps)
{
    std::printf("-- %s\n", deps ? "deps" : "no-deps");

    BPatch bpatch;
    std::string mutatee{std::string(ARTIFACT_DIR) + "/mutatee"};
    BPatch_binaryEdit *be{bpatch.openBinary(mutatee.c_str(), deps)};
    if (be == nullptr)  {
        std::fprintf(stderr, "openBinary(%s) failed\n", mutatee.c_str());
        return false;
    }

    BPatch_image *img{be->getImage()};
    BPatch_object *exe{objectNamed(img, "mutatee")};
    if (exe == nullptr)  {
        std::fprintf(stderr, "no object named mutatee in the image\n");
        return false;
    }
    if (deps && objectNamed(img, "libdef") == nullptr)  {
        std::fprintf(stderr, "libdef.so is not in the image\n");
        return false;
    }

    checkImportedName(t, img, exe, deps);
    checkDefinedName(t, img, exe);
    return true;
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
    std::vector<bool> scenarios{false, true};   // the value of deps
    std::string arg{argc == 2 ? argv[1] : ""};
    if (arg == "no-deps")  {
        scenarios = {false};
    }  else if (arg == "deps")  {
        scenarios = {true};
    }  else if (argc != 1)  {
        std::fprintf(stderr, "usage: %s [no-deps|deps]\n", argv[0]);
        return SetupError;
    }

    putArtifactDirOnLibraryPath();

    Tally t;
    bool setupOk{true};
    for (bool deps : scenarios)  {
        if (!runScenario(t, deps))
            setupOk = false;
    }

    const char *result{!setupOk ? "SETUP ERROR"
                       : t.failures != 0 ? "FAILURES" : "ALL PASS"};
    std::printf("%s: %d of %d checks failed\n", result, t.failures, t.checks);

    if (!setupOk)
        return SetupError;
    return t.failures == 0 ? Pass : Fail;
}
