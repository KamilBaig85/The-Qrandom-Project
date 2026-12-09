# qrandom Setup and Testing

## Requirements

- QEMU source code (tested with QEMU 10.2.1)
- Linux build dependencies for QEMU
- Ubuntu or another compatible Linux guest
- Linux kernel headers matching the guest's running kernel
- GCC and Make

## 1. Integrate the QEMU Device

Copy `qrandom-pci.c` into:


qemu/hw/misc/qrandom-pci.c


Apply the integration patch from the repository root of the QEMU source tree:


git apply /path/to/qrandom/patches/qemu-integration.patch


Configure and build QEMU:


mkdir build
cd build

../configure \
  --target-list=x86_64-softmmu \
  --enable-debug \
  --disable-werror \
  --disable-docs

ninja


## 2. Start a VM with qrandom

Add the custom device to the QEMU command:


-device qrandom-pci,id=qrandom0


Use a QEMU machine with a PCIe-capable chipset, such as Q35.

## 3. Build the Linux Driver

Inside the Linux guest:


cd driver
make


Load the driver:


sudo insmod qrandom.ko


## 4. Verify the Device

Check PCI detection:

lspci -nn | grep 1234:11e9


Check the driver binding:


lspci -nnk -d 1234:11e9


Check the userspace interface:


ls -l /dev/qrandom


## 5. Read Random Bytes

Read 32 bytes:

head -c 32 /dev/qrandom | xxd


Read 64 bytes:

head -c 64 /dev/qrandom | xxd


## Notes

The QEMU device uses QEMU's cryptographic random-byte API as its data source.

This project is an educational prototype I made to test, not a security-audited replacement for `/dev/urandom`.
