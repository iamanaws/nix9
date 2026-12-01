# Run the VM

The [quick start](quickstart.md#try-the-vm) boots a temporary VM with Nix
installed. The VM uses two CPUs, 2 GiB RAM and a serial console.

## Native development

The archive includes Nix, a pinned package set and a signed development-tool
cache. Without cached outputs, preparing it builds native packages in a VM.

Try the included C project:

```sh
mkdir /tmp/hello
cp $nix9/hello/* /tmp/hello
cd /tmp/hello
nix-shell default.nix --run 'mk && ./6.out'
```

It prints `hello from nix9`. Continue with [native Nix](native.md) or
[system configuration](configuration.md).

## Persistent disks

Build the stock image and create a writable disk beside it. Keep the
`result-vm` link so garbage collection retains the backing image. Setup
refuses to replace an existing disk:

```sh
nix build .#vm-image -o result-vm
nix run .#setup-vm
nix run .#run-vm
```

`setup-vm` and `run-vm` accept a disk filename. The default is
`9front.hjfs.amd64.qcow2`. [Install the bootstrap](#package-archives) once.
On later boots, run `nix run .#run-vm` and source
`/usr/local/pkg/nix9/activate` in the guest. For a display, use
`nix run .#run-vm -- --graphics` and follow [graphical sessions](workstation.md).

For other VM settings, run QEMU directly:

```sh
nix develop -c qemu-system-x86_64 -enable-kvm -m 4G -smp 4 \
  -display none -monitor none -serial stdio \
  -drive file=9front.hjfs.amd64.qcow2,format=qcow2,if=virtio -nic user
```

Run `fshalt` and wait for `done halting` before stopping QEMU with Ctrl-C.

## Package archives

To install Nix on the stock VM, build and serve the bootstrap archive in
another host terminal:

```sh
mkdir -p vm-share
nix build .#native-bootstrap -o vm-share/package.tar
nix develop -c python -m http.server 8000 --bind 127.0.0.1 --directory vm-share
```

On the guest, configure networking and extract the archive:

```sh
ip/ipconfig ether /net/ether0
cd / && hget http://10.0.2.2:8000/package.tar | tar x
. /usr/local/pkg/nix9/activate
```

Stop the HTTP server after the transfer. For individual toolsets, use the same
build and transfer commands with the corresponding target and activation script:

| Target | Contents | Activation |
| --- | --- | --- |
| `guest-environment` | Lua and the checksum tool. | `. /usr/local/env/default/activate` |
| `guest-development` | Native Plan 9 C and APE tools, headers and runtimes. | `. /usr/local/env/development/activate` |

Use `6c -o main.6 main.c` and `6l -o main main.6` for Plan 9 C, or
`pcc -o main main.c` for APE POSIX C.
