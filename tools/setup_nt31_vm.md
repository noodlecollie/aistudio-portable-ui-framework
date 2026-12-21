<!-- Generated using Google AI Studio (2026-12-12). -->
<!-- Edits by Jonathan Poncelet -->

# Preparing the Golden Windows NT 3.1 QEMU VM Image

Because Windows NT 3.1 is proprietary Microsoft software, the golden VM image must be created from your own licensed media and stored privately (for example, as a compressed GitHub Release asset on a private repository).

## 1. Install MS-DOS

MS-DOS is a prerequisite for installing Windows NT 3.1.

The following is an adaptation of https://computernewb.com/wiki/QEMU/Guests/MS-DOS_3.30. MS-DOS version 6.0 is used here instead of 3.30, because we need CD-ROM support. Download the MS-DOS 6.0 floppy images from here: https://winworldpc.com/download/c3ae7c56-c2a1-e280-a1c2-ab11c3a4c2ac

```bash
# Create a full-size hard disk image
qemu-img create -f qcow2 nt31-golden.qcow2 512M

# Start a DOS machine (replace /path/to/dos/disk1.img
# with the path to DOS disk 1).
# Use -cpu 486 (without KVM host passthrough)
# to avoid NT 3.1's 1993 CPUID bug.
qemu-system-i386 \
  -M pc -m 64 -cpu 486 \
  -hda nt31-golden.qcow2 \
  -net nic,model=ne2k_isa -net user \
  -vga std \
  -monitor stdio \
  -rtc base=localtime \
  -fda /path/to/dos/disk1.img
```

Follow the on-screen instructions. To insert new DOS disks when required, go back to the terminal in which QEMU is running, and execute:

```bash
change floppy0 path/to/next/disk.img
```

After performing all steps above, the base MS-DOS system should be installed. When the installer asks you to restart, just close the virtual machine.

## 2. Install CD-ROM driver

A CD-ROM driver is required in order to install Windows NT 3.1 from a CD image.

Download the [Oak CD-ROM Driver](https://www.dosdays.co.uk/topics/Software/optical_downloads.php). With `oakcdrom.sys` in the current directory, run the following:

```bash
qemu-img create -f raw cddriver.img 1440K
mformat -i cddriver.img -f 1440 ::
mtools -c mcopy -i cddriver.img oakcdrom.sys ::
```

Verify the image:

```bash
mdir -i cddriver.img ::
```

This should display:

```
 Volume in drive : has no label
 Volume Serial Number is 33C2-A105
Directory for ::/

oakcdrom sys     41302 2026-12-21  10:27
        1 file               41 302 bytes
                          1 416 192 bytes free
```

Then, with the MS-DOS system set up as per the previous section, run:

```bash
# Start the DOS machine
qemu-system-i386 \
  -M pc -m 64 -cpu 486 \
  -hda nt31-golden.qcow2 \
  -net nic,model=ne2k_isa -net user \
  -vga std \
  -monitor stdio \
  -rtc base=localtime \
  -fda cddriver.img

# In DOS, run:
#   a:
#   copy OAKCDROM.SYS c:
# Then modify CONFIG.SYS and AUTOEXEC.BAT:
#   c:
#   echo DEVICE=OAKCDROM.SYS /D:MSCD001 [/L:D] >> CONFIG.SYS
#   echo MSCDEX /D:MSCD001 >> AUTOEXEC.BAT
```

To verify the driver loads, go back to the QEMU terminal and run:

```bash
sendkey ctrl-alt-delete
```

## 3. Install Windows NT 3.1

With MS-DOS and a CD-ROM driver in place, Windows NT 3.1 can now be installed:

```bash
# Create a blank floppy disk image for the boot disk:
qemu-img create -f raw ntinsaller.img 1440K

# Start the DOS machine to format the image.
# Unfortunately this does have to be done
# through the machine and not through mtools...
qemu-system-i386 \
  -M pc -m 64 -cpu 486 \
  -hda nt31-golden.qcow2 \
  -net nic,model=ne2k_isa -net user \
  -vga std \
  -monitor stdio \
  -rtc base=localtime \
  -fda ntinstaller.img

# In DOS, run:
#  format A:
# Label the disk whatever you want.

# Create a second floppy disk image for the recovery disk:
qemu-img create -f raw ntinsaller.img 1440K

# Format the new image:
qemu-system-i386 \
  -M pc -m 64 -cpu 486 \
  -hda nt31-golden.qcow2 \
  -net nic,model=ne2k_isa -net user \
  -vga std \
  -monitor stdio \
  -rtc base=localtime \
  -fda ntinstaller.img

# In DOS, run:
#  format A:

# Now start the DOS machine with different arguments:
qemu-system-i386 \
  -M pc -m 64 -cpu 486 \
  -hda nt31-golden.qcow2 \
  -net nic,model=ne2k_isa -net user \
  -vga std \
  -monitor stdio \
  -rtc base=localtime \
  -cdrom nt31_install.iso \
  -fda ntinstaller.img

# In DOS, run:
#   xcopy /v D:\I386\ C:\install\
# This will take a bit of time. Once done, run:
#   C:\install\winnt /F /C
# Provide C:\install\ as the path when requested.

# After the first stage, the installer will request a restart.
# Firstly, go to the QEMU terminal and execute:
boot_set a

# Then perform the restart.
```

During setup:
- Choose to keep the existing file system intact.
- Leave `C:\winnt` as the installation directory.
- Install **TCP/IP** networking with the **Novell NE2000** (`ne2k_isa`, I/O `0x300`, IRQ `9`) or **AMD PCnet** driver.
- These instructions assume that you use `admin` as the admin password, `ci` as the username and `password` as the user password.

To configure networking:
- Open `Control Panel` and then `Network`.
- Install TCP/IP: click Add Software, select TCP/IP Protocol and related components, click Continue, and follow the prompts to copy the files. Provide `C:\install\` as the path to the installation media.
- Configure static IP `10.0.2.15`, subnet `255.255.255.0`, gateway `10.0.2.2` (QEMU user-mode networking defaults).

## 2. Build & Install `nt31_agent.exe`

Build the NT 3.1 guest agent from Ubuntu 24.04 or Windows 11:

```bash
cmake --preset ubuntu-nt31-clang-x86
cmake --build --preset ubuntu-nt31-clang-x86 --target nt31_agent
```

Create a floppy disk image containing the guest agent.

```bash
mv nt31_agent.exe cuiagent.exe
qemu-img create -f raw cuiagent.img 1440K
mformat -i cuiagent.img -f 1440 ::
mtools -c mcopy -i cuiagent.img cuiagent.exe ::
mdir -i cuiagent.img ::

# Start the machine with the image mounted:
qemu-system-i386 \
  -M pc -m 64 -cpu 486 \
  -hda nt31-golden.qcow2 \
  -net nic,model=ne2k_isa -net user \
  -vga std \
  -monitor stdio \
  -rtc base=localtime \
  -fda cuiagent.img
```

Copy `A:\cuiagent.exe` into the NT 3.1 guest (e.g. `C:\cui\cuiagent.exe`) and add it to the Startup group (or launch it on the logged-in desktop).

Follow the steps [here](https://www.vbforums.com/showthread.php?30324-How-to-Startup-NT-without-needing-to-login) to enable `AutoAdminLogon` to bypass the Ctrl-Alt-Delete requirement on boot.

Additionally, the time given to the system selection menu at boot can be reduced by going into `Control Panel` and then `System`, and reducing the countdown time in the settings window.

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
