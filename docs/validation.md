# Tests

From the checkout on x86_64 Linux, run the host configuration and executable
format checks:

```sh
nix flake check
```

Guest suites use the pinned 9front image. Nix builders need KVM access. To run a suite and read its results:

```sh
nix build .#native-shared-store-tests -o result-tests -L
cat result-tests/results.json
```

Use `nix flake show` to list targets and `--rebuild` to rerun a cached suite.
Most suites write `results.json`. VM tests discard their disk changes.

## Coverage

| Target | Coverage |
| --- | --- |
| `c-abi-tests`, `ape-tests` | Compatibility between native and cross-built objects. See [package and compiler suites](../tests/cross.nix). |
| `nix-util-tests` | Core Nix operations, native builds, evaluator fetches and the store. See [Nix suites](../tests/nix.nix). |
| `native-bootstrap-cache-tests` | Offline substitution of the bootstrap packages. |
| `native-update-tests`, `native-release-tests` | Upgrades, rollback and garbage collection. |
| `native-shared-store-tests`, `native-user-tests` | Authenticated builds, profiles, development shells and shared homes across CPUs. |
| `native-ndb-tests`, `native-storage-tests` | Discovery and storage across boots and rollbacks. See [native suites](../tests/native.nix) for other services. |
| `native-deployment-tests`, `native-health-tests` | Deployment, recovery and health checks on running services. |

To exercise the public four-machine workflow, run `nix run .#lab-tests -- ./lab-results`.
It covers remote compilation, builder outages, CPU updates and restart. Your
user needs KVM access to run the lab and benchmarks directly.

Compiler tests use image libraries as native baselines. Go checks omit cgo and
the full upstream suite. See [verification limits](feasibility.md#verification-limits)
for untested failure cases.

## Native development benchmark

Use a new results directory on persistent storage for each run. Stop other VM
tests before comparing times.

```sh
nix run .#benchmark-native -- nix9-performance
nix run .#benchmark-users -- nix9-users-performance
```

The standalone benchmark measures bootstrap transfer and extraction, evaluation,
source import, first and cached builds, and shell entry. It also checks source
edits, offline reboot, rollback and GC.

The distributed benchmark uses the [four-machine lab](lab.md) with two vCPUs
and 2 GiB RAM per guest. The CPUs share a writable checkout of `clone` on CWFS
and compile in separate directories. `build` sends compilation to `batch`.
Checks cover copying files, independent profiles, rebuilding after an edit and
reusing the original result after restoring the source.

Provisioning, project transfer, the first build and shell warmup are timed
separately. Warm commands have three samples per CPU:

- `MACHINE/login/*` includes a fresh `rcpu` login.
- `MACHINE/session/*` measures evaluation, import, cached builds or shell entry in an existing CPU session.
- `MACHINE/shell/*` measures `mk` inside an open development shell.

To reuse a lab, append `--lab ./nix9-lab` to the distributed benchmark command.
The benchmark preserves its initial running or stopped state and leaves the new
project on CWFS. An existing lab may already have a warm toolchain.

Both benchmarks keep completed measurements in `timings.json` and write
`results.json` after success. Temporary VM disks are removed on exit.
