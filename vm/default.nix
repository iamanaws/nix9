{
  pkgs,
  ninefront,
  nativeBootstrap,
  python,
  testSupport,
}:
let
  qemu = "exec qemu-system-x86_64 -enable-kvm -m 2G -smp 2 -monitor none -serial stdio -nic user";
in
rec {
  # Reuse upstream's pinned release and serial-console preparation.
  vm = (pkgs.callPackage (ninefront + "/vm.nix") { }).overrideAttrs (old: {
    requiredSystemFeatures = (old.requiredSystemFeatures or [ ]) ++ [ "kvm" ];
  });
  nativeImage =
    pkgs.runCommand "9front-nix.qcow2"
      {
        requiredSystemFeatures = [ "kvm" ];
        nativeBuildInputs = [
          pkgs.qemu
          python
        ];
      }
      ''
        qemu-img create -f qcow2 -F qcow2 -b ${vm}/9front.qcow2 "$out"
        PYTHONPATH=${testSupport [ ]} python - "$out" <<'PYTHON'
        import sys
        from guest import boot

        media = "file=${nativeBootstrap},format=raw,readonly=on,if=virtio"
        with boot("qemu-system-x86_64", sys.argv[1], snapshot=False, configure_network=False,
                  qemu_options=["-drive", media]) as guest:
            guest.child.timeout = 3600
            guest.command("cd / && tar xf /dev/sdG0/data")
            guest.command(". /usr/local/pkg/nix9/activate && nix-build --version")
        PYTHON
      '';
  nativeVM = pkgs.writeShellApplication {
    name = "native-vm";
    runtimeInputs = [ pkgs.qemu ];
    text = ''
      ${qemu} -display none -snapshot -drive file=${nativeImage},format=qcow2,if=virtio
    '';
  };
  setup = pkgs.writeShellApplication {
    name = "setup-vm";
    runtimeInputs = [ pkgs.qemu ];
    text = ''
      disk="''${1:-9front.hjfs.amd64.qcow2}"
      if [[ -e "$disk" || -L "$disk" ]]; then
        echo "Refusing to replace existing disk: $disk" >&2
        exit 1
      fi
      qemu-img create -f qcow2 -F qcow2 -b ${vm}/9front.qcow2 "$disk"
    '';
  };
  run = pkgs.writeShellApplication {
    name = "run-vm";
    runtimeInputs = [ pkgs.qemu ];
    text = ''
      display=none
      if [[ "''${1:-}" == --graphics ]]; then
        display=gtk
        shift
      fi
      if [[ $# -gt 1 ]]; then
        echo "Usage: run-vm [--graphics] [disk.qcow2]" >&2
        exit 1
      fi
      disk="''${1:-9front.hjfs.amd64.qcow2}"
      if [[ ! -f "$disk" ]]; then
        echo "Run nix run .#setup-vm first (missing $disk)" >&2
        exit 1
      fi
      ${qemu} -display "$display" -drive "file=$disk,format=qcow2,if=virtio"
    '';
  };
}
