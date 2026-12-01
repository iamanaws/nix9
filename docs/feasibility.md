# Status and limitations

The [Nix package](../pkgs/nix/default.nix) pins the upstream release.
[Cross-build recipes](../pkgs/nix) compile Nix and its C++ dependencies on Linux
using [cc9](../pkgs/cc9). Native C and Go development work inside 9front.

## Port constraints

| Area | Constraints |
| --- | --- |
| Builds | Upstream Nix scheduling with a 9front process backend and authenticated [remote CPU builders](builders.md). Input-addressed and flat or recursive fixed outputs work. Remote slots are counted on each submitting machine. No full sandbox; undeclared host files remain accessible. |
| Evaluator | Upstream no-GC mode for short runs. The modern `nix` CLI, flakes and `builtins.fetchGit` are unported. |
| C++ and ABI | cc9 uses the SysV ABI, requiring separate dependencies from Plan 9 and APE archives. The build omits libarchive disk APIs. Coroutine stacks and libsodium allocations lack guard pages. |
| Filesystem | NARs preserve links and unsupported names, but extraction rejects them before writing. Native symlink resolution is missing. |
| Store | Each writable store has one native owner. The authenticated [shared store](native.md#shared-store) supports builds, per-user roots and profiles on one CPU. Clients of a store must share its canonical path and kernel service namespace, with one connection per store per process. GC, verification, repair and schema changes require exclusive client access. Automatic GC, runtime root discovery, indirect roots, `nix-env` and WAL are unavailable. |
| Processes and locks | Pipes, PATH, environments, wait, kill, exclusive path locks and cancellation notes work. Generic file locks, Unix credential APIs, process groups, signal threads and PTYs are unported. Server crashes may leave lock markers. |
| Machine configuration | Each machine has its own writable store and generations. Operators provision keys, kernels and disks, create accounts on file servers other than managed CWFS, and coordinate reboots. Backups cover declared CWFS trees. Full machine restoration and daemon supervision are manual. |

## Verification limits

[Tests](validation.md) cover native builds, NAR round trips, concurrent clients,
offline recovery and system generations. They do not cover torn writes, abrupt
power loss during initial hook installation or generation selection, external IPv6,
DHCP renewal through lease expiration, or power loss while updating FAT boot settings.

For download trust restrictions, see [HTTPS policy](transport.md#https-trust).
For local changes and their upstream owners, see [patches](upstream.md).
