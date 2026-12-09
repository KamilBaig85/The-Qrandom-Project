
/*
 * qrandom - Custom virtual PCIe randomness device
 *
 * Prototype implementation for the qrandom project.
 */

#include "qemu/osdep.h"
#include "system/memory.h"
#include "hw/pci/pci.h"
#include "hw/pci/pci_device.h"
#include "qemu/units.h"
#include "qemu/module.h"
#include "qemu/error-report.h"
#include "crypto/random.h"
#include "qom/object.h"

#define TYPE_QRANDOM_PCI "qrandom-pci"

typedef struct QRandomPCIState QRandomPCIState;

DECLARE_INSTANCE_CHECKER(QRandomPCIState, QRANDOM_PCI,
                         TYPE_QRANDOM_PCI)

#define QRANDOM_VENDOR_ID     0x1234
#define QRANDOM_DEVICE_ID     0x11e9

#define QRANDOM_REG_STATUS    0x00
#define QRANDOM_REG_DATA      0x04
#define QRANDOM_REG_CONTROL   0x08
#define QRANDOM_REG_VERSION   0x0C

#define QRANDOM_STATUS_READY  0x01
#define QRANDOM_CONTROL_ENABLE 0x01

struct QRandomPCIState {
    PCIDevice parent_obj;
    MemoryRegion mmio;
    bool enabled;
};

static uint64_t qrandom_mmio_read(void *opaque, hwaddr addr,
                                  unsigned size)
{
    QRandomPCIState *s = opaque;
    uint32_t value = 0;
    Error *err = NULL;

    if (size != 4) {
        return 0;
    }

    switch (addr) {
    case QRANDOM_REG_STATUS:
        value = s->enabled ? QRANDOM_STATUS_READY : 0;
        break;

    case QRANDOM_REG_DATA:
        if (!s->enabled) {
            return 0;
        }

        if (qcrypto_random_bytes(&value, sizeof(value), &err) < 0) {
            if (err) {
                error_report_err(err);
            } else {
                error_report("qrandom: failed to generate random data");
            }
            return 0;
        }
        break;

    case QRANDOM_REG_CONTROL:
        value = s->enabled ? QRANDOM_CONTROL_ENABLE : 0;
        break;

    case QRANDOM_REG_VERSION:
        value = 1;
        break;

    default:
        value = 0;
        break;
    }

    return value;
}

static void qrandom_mmio_write(void *opaque, hwaddr addr,
                               uint64_t value, unsigned size)
{
    QRandomPCIState *s = opaque;

    if (size != 4) {
        return;
    }

    switch (addr) {
    case QRANDOM_REG_CONTROL:
        s->enabled = (value & QRANDOM_CONTROL_ENABLE) != 0;
        break;

    default:
        break;
    }
}

static const MemoryRegionOps qrandom_mmio_ops = {
    .read = qrandom_mmio_read,
    .write = qrandom_mmio_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .valid = {
        .min_access_size = 4,
        .max_access_size = 4,
    },
    .impl = {
        .min_access_size = 4,
        .max_access_size = 4,
    },
};

static void qrandom_pci_realize(PCIDevice *pdev, Error **errp)
{
    QRandomPCIState *s = QRANDOM_PCI(pdev);

    (void)errp;

    memory_region_init_io(&s->mmio, OBJECT(s), &qrandom_mmio_ops,
                          s, "qrandom-mmio", 4 * KiB);

    pci_register_bar(pdev, 0, PCI_BASE_ADDRESS_SPACE_MEMORY, &s->mmio);
}

static void qrandom_pci_class_init(ObjectClass *class, const void *data)
{
    PCIDeviceClass *k = PCI_DEVICE_CLASS(class);
    DeviceClass *dc = DEVICE_CLASS(class);

    k->realize = qrandom_pci_realize;
    k->vendor_id = QRANDOM_VENDOR_ID;
    k->device_id = QRANDOM_DEVICE_ID;
    k->revision = 0x01;
    k->class_id = PCI_CLASS_OTHERS;

    set_bit(DEVICE_CATEGORY_MISC, dc->categories);
}

static const TypeInfo qrandom_pci_types[] = {
    {
        .name = TYPE_QRANDOM_PCI,
        .parent = TYPE_PCI_DEVICE,
        .instance_size = sizeof(QRandomPCIState),
        .class_init = qrandom_pci_class_init,
        .interfaces = (const InterfaceInfo[]) {
            { INTERFACE_CONVENTIONAL_PCI_DEVICE },
            { },
        },
    }
};

DEFINE_TYPES(qrandom_pci_types)
