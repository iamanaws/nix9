# nix9

Build packages and configure 9front systems with Nix. nix9 supports native
builds on amd64 and cross-compilation on Linux. The VM and guest tests use
the image recipe from [9front-in-a-box](https://github.com/majiru/9front-in-a-box).

The port is experimental. Native builds lack a full sandbox. See
[status and limitations](docs/feasibility.md).

## Quick start

On x86_64 Linux with KVM and Nix flakes enabled, run from the checkout:

```sh
nix run .#native-vm
```

Press Enter at the boot arguments and user prompts. At `term%`, build a package:

```sh
. /usr/local/pkg/nix9/activate
nix-build '<nix9>' -A fortune
```

The VM discards changes on exit. See [Getting started](docs/quickstart.md) for
shutdown, persistent disks and installation on an existing 9front system.

The flake includes `nix9.cachix.org` as an optional binary cache to save build
time. A trusted cache can supply modified outputs, so only use it if you trust me.

## Documentation

| Guide | Contents |
| --- | --- |
| [Native Nix](docs/native.md) | Packages, environments and store maintenance. |
| [Configuration](docs/configuration.md) | Machine settings, generations and rollback. |
| [Services](docs/services.md) | Networking, authentication and file sharing. |
| [Installation](docs/installation.md) | CPU, authentication and file servers in one inventory. |
| [Deployment](docs/deployment.md) | Update machines and inspect their running systems. |

See [package development](docs/development.md) for toolchains, recipes and development shells.
