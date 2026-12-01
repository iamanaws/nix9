# Getting started

## Try the VM

Run `nix run .#native-vm` from the checkout on x86_64 Linux. Your user needs
access to `/dev/kvm`. Nix builders also need KVM when building the images
locally. Nix prepares the image on the first run and reuses it on later boots.
Each session gets a temporary writable disk.

Press Enter at the boot arguments and user prompts. A missing-display message
from Rio is expected on the serial console. At `term%`:

```sh
. /usr/local/pkg/nix9/activate
nix-build '<nix9>' -A fortune
result=`{cat /usr/local/nix/state/gcroots/result}
$result/bin/fortune
```

Run `fshalt`, wait for `done halting`, then press Ctrl-C to stop QEMU.
For a writable disk that survives restarts, use the [persistent VM](vm.md#persistent-disks).

## Install Nix on 9front

On the Linux host, build the bootstrap archive:

```sh
nix build .#native-bootstrap -o result-native-bootstrap
```

Copy the archive to `/tmp/bootstrap.tar` on the amd64 9front machine.
As a user with write access to `/usr/local`, extract it and activate Nix:

```sh
cd / && tar xf /tmp/bootstrap.tar
. /usr/local/pkg/nix9/activate
```

Source the activation script again on later logins. Follow [system configuration](configuration.md)
to build and select a machine generation.

## Run a distributed installation

Run `nix run .#lab` for a persistent [development lab](lab.md) with an
authentication server, a CWFS file server and two CPU servers. For your own
machines, follow the [installation walkthrough](install.md).
