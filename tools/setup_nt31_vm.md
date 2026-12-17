<!-- Generated using Google AI Studio (2026-12-12). -->

# Preparing the Golden Windows NT 3.1 QEMU VM Image

Because Windows NT 3.1 is proprietary Microsoft software, the golden VM image must be created from your own licensed media and stored privately (for example, as a compressed GitHub Release asset on a private repository).

## 1. Create the Base Disk & Install Windows NT 3.1

Use `-cpu 486` (without KVM host passthrough) to avoid NT 3.1's 1993 `CPUID` bug:

```bash
qemu-img create -f qcow2 nt31-golden.qcow2 512M

qemu-system-i386 \
  -M pc -m 64 -cpu 486 \
  -drive file=nt31-golden.qcow2,format=qcow2,if=ide,index=0 \
  -fda nt31_boot_disk.img \
  -cdrom nt31_install.iso \
  -vga std \
  -net nic,model=ne2k_isa -net user
```

During setup:
- Install **TCP/IP** networking with the **Novell NE2000** (`ne2k_isa`, I/O `0x300`, IRQ `9`) or **AMD PCnet** driver.
- Configure static IP `10.0.2.15`, subnet `255.255.255.0`, gateway `10.0.2.2` (QEMU user-mode networking defaults).

## 2. Build & Install `nt31_agent.exe`

Build the NT 3.1 guest agent from Ubuntu 24.04 or Windows 11:

```bash
cmake --preset ubuntu-nt31-clang-x86
cmake --build --preset ubuntu-nt31-clang-x86 --target nt31_agent
```

Copy `build/ubuntu-nt31-clang-x86/nt31_agent.exe` into the NT 3.1 guest (e.g. `C:\CUI\nt31_agent.exe`) and add it to the Startup group (or launch it on the logged-in desktop).

## 3. Save the Live `ready` Snapshot

Start QEMU with a monitor console, log in to the NT 3.1 desktop, verify `nt31_agent.exe` prints `listening on TCP port 9000...`, then save the live RAM/disk state:

```bash
qemu-system-i386 \
  -M pc -m 64 -cpu 486 \
  -drive file=nt31-golden.qcow2,format=qcow2,if=ide,index=0 \
  -vga std \
  -net nic,model=ne2k_isa -net user,hostfwd=tcp:127.0.0.1:19000-:9000 \
  -monitor stdio
```

At the `(qemu)` prompt:

```text
(qemu) savevm ready
(qemu) quit
```

## 4. Link into Local CTest & GitHub Actions CI

- **Local testing**:
  ```bash
  cmake --preset ubuntu-nt31-clang-x86 -DCUI_NT31_VM_IMAGE=/path/to/nt31-golden.qcow2
  cmake --build --preset ubuntu-nt31-clang-x86
  ctest --test-dir build/ubuntu-nt31-clang-x86 --output-on-failure
  ```
- **GitHub Actions CI**:
  1. Compress the golden image: `gzip -c nt31-golden.qcow2 > nt31-golden.qcow2.gz`
  2. Upload `nt31-golden.qcow2.gz` as a Release asset on a **private** GitHub repository (e.g. `your-user/cui-nt31-vm-private`).
  3. Configure two repository secrets on your Cui repository:
     - `NT31_VM_REPO`: `your-user/cui-nt31-vm-private`
     - `NT31_VM_TOKEN`: Fine-grained PAT with `Contents: Read` access to the private VM repository.
