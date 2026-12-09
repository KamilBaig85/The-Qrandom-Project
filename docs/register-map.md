# qrandom PCIe Register Map

The qrandom device exposes a 4 KB MMIO region through PCI BAR0.

All registers use 32-bit little-endian accesses.

| Offset | Register | Access | Description |
|---|---|---|---|
| 0x00 | STATUS | Read | Bit 0 indicates device readiness |
| 0x04 | DATA | Read | Returns a 32-bit random value |
| 0x08 | CONTROL | Read/Write | Bit 0 enables the device |
| 0x0C | VERSION | Read | Returns device version 1 |

## STATUS (0x00)

- Bit 0 = 1: Device ready.
- Bit 0 = 0: Device not ready.

## DATA (0x04)

Returns a newly generated 32-bit random value when read.

## CONTROL (0x08)

- Bit 0 = 1: Enable device.
- Bit 0 = 0: Disable device.

## VERSION (0x0C)

Returns the device version.

## Communication

The Linux driver maps BAR0 and uses MMIO operations to communicate with the device.
