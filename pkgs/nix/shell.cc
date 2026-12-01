#include "nix/store/local-store.hh"
#include "nix/store/store-open.hh"
#include "nix/store/derivations.hh"
#include "nix/store/derivation-options.hh"
#include "nix/store/globals.hh"
#include "nix/store/plan9-roots.hh"
#include "nix/util/current-process.hh"
#include "nix/util/file-system.hh"
#include "nix/util/util.hh"
#include <unistd.h>

extern "C" long n9_rfork(int);
extern "C" void cc9_kill_threads(void);
extern "C" int cc9_errno_from_errstr_or(int);

namespace nix {

[[noreturn]] static void runRootedProgram(Store &store, const StorePath &output,
    const std::filesystem::path &root, const std::filesystem::path &program, Strings arguments)
{
    if (!store.isValidPath(output))
        throw InvalidPath("cannot run invalid path '%s'", store.printStorePath(output));
    if (!pathExists(program))
        throw Error("launcher '%s' does not exist", PathFmt(program));

    auto rootFd = createPlan9ShellRoot(store, output, root);

    Strings args{program.string()};
    args.splice(args.end(), arguments);
    auto argPtrs = stringsToCharPtrs(args);
    restoreProcessContext();
    logger->stop();
    // Native exec does not terminate cc9's sibling worker processes.
    cc9_kill_threads();
    execv(program.c_str(), argPtrs.data());
    throw SysError("executing launcher '%s'", program.string());
}

[[noreturn]] void runDevelopmentShell(Store &store, const Derivation &drv,
    const StorePathSet &inputs, const std::filesystem::path &directory,
    const std::filesystem::path &root, const std::optional<std::string> &command,
    bool pure, const StringSet &keepVars)
{
    auto setup = drv.env.find("__nix9ShellSetup");
    if (setup == drv.env.end())
        throw UsageError("derivation has no rc shell setup; use stdenv.mkDerivation");
    if (drv.structuredAttrs)
        throw UsageError("structured shell environments are not supported");
    auto quote = [](std::string_view value) {
        return "'" + replaceStrings(std::string(value), "'", "''") + "'";
    };
    const auto &tools = drv.env.at("tools");
    auto options = derivationOptionsFromStructuredAttrs(store, drv.env, get(drv.structuredAttrs));
    auto env = drv.env;
    env.erase("__nix9ShellSetup");
    StringMap sessionPaths;
    unsigned fileNr = 0;
    for (const auto &name : options.passAsFile) {
        auto value = env.find(name);
        if (value == env.end()) continue;
        auto path = directory / (".attr-" + std::to_string(fileNr++));
        writeFile(path, value->second);
        env[name + "Path"] = path.string();
        sessionPaths[name + "Path"] = "/" + path.filename().string();
        env.erase(value);
    }
    for (auto name : {"NIX_BUILD_TOP", "TMPDIR", "TEMPDIR", "TMP", "TEMP"}) {
        env[name] = directory.string();
        sessionPaths[name] = "";
    }
    env["NIX_STORE"] = store.storeDir;
    env["NIX_BUILD_CORES"] = std::to_string(
        settings.getLocalSettings().buildCores ? settings.getLocalSettings().buildCores : settings.getDefaultCores());
    env["IN_NIX_SHELL"] = pure ? "pure" : "impure";
    // Each invocation owns its directory and cleanup. The rooted script can
    // be reused across invocations with the same environment and inputs.
    std::string enter = "rfork ne\nflag e +\nfn sigexit {\n"
        "  nix9ShellStatus=$status\n  " + quote(tools + "/bin/rm") + " -rf " + quote(directory.string()) +
        "\n  exit $nix9ShellStatus\n}\nNIX_BUILD_TOP=" + quote(directory.string()) + "\ncflag=()\n. $*\n";
    std::string script;
    for (const auto &[name, value] : env) {
        auto path = sessionPaths.find(name);
        auto rhs = path == sessionPaths.end() ? quote(value) : "$NIX_BUILD_TOP^" + quote(path->second);
        script += quote(name) + "=" + rhs + "\n";
    }
    if (pure) script += "path=()\nPATH=''\n";
    script += setup->second + "\n";
    if (auto hook = env.find("shellHook"); hook != env.end()) script += hook->second + "\n";
    auto shell = quote(drv.builder) + " -m " + quote(tools + "/rcmain");
    script += "flag e -\nfn sigint {}\nif(~ $#* 0) " + shell + " -i\nif not " + shell + " $*\nexit $status\n";
    auto launcher = store.makeFixedOutputPathFromCA("nix-shell", TextInfo{
        .hash = hashString(HashAlgorithm::SHA256, script), .references = inputs});
    store.addTempRoot(launcher);
    if (!store.isValidPath(launcher)) {
        StringSource source(script);
        launcher = store.addToStoreFromDump(source, "nix-shell", FileSerialisationMethod::Flat,
            ContentAddressMethod::Raw::Text, HashAlgorithm::SHA256, inputs, NoRepair);
    }
    Strings args{"-m", tools + "/rcmain", "-e", "-c", std::move(enter), store.printStorePath(launcher)};
    if (command) args.insert(args.end(), {"-c", *command});
    if (pure) {
        if (n9_rfork(1 << 1 /* RFENVG */) == -1)
            throw SysError(cc9_errno_from_errstr_or(EIO), "creating shell environment");
        // Leave retained /env files intact, including rc lists and functions.
        Paths discarded;
        for (const auto &entry : DirectoryIterator{"/env"})
            if (!keepVars.contains(entry.path().filename().string()))
                discarded.push_back(entry.path().string());
        for (const auto &path : discarded) std::filesystem::remove(path);
    }
    runRootedProgram(store, launcher, root, drv.builder, std::move(args));
}

[[noreturn]] void runEnvironmentSession(int argc, char **argv)
{
    if (argc < 1) throw UsageError("expected a store path for the environment session");
    auto store = openStore().dynamic_pointer_cast<LocalStore>();
    if (!store) throw UsageError("environment sessions require a local store");
    auto output = store->parseStorePath(argv[0]);
    auto root = makeTempPath(store->config->stateDir.get() / "gcroots", "nix-session");
    Strings args;
    for (int i = 1; i < argc; ++i) args.push_back(argv[i]);
    runRootedProgram(*store, output, root, store->toRealPath(output) / "session.rc", std::move(args));
}

}
