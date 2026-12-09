
// SPDX-License-Identifier: GPL-2.0
/*
 * qrandom - Custom PCIe randomness driver
 */

#include <linux/module.h>
#include <linux/pci.h>
#include <linux/io.h>
#include <linux/fs.h>
#include <linux/miscdevice.h>
#include <linux/uaccess.h>
#include <linux/mutex.h>
#include <linux/kernel.h>

#define QRANDOM_VENDOR_ID       0x1234
#define QRANDOM_DEVICE_ID       0x11e9

#define QRANDOM_REG_STATUS      0x00
#define QRANDOM_REG_DATA        0x04
#define QRANDOM_REG_CONTROL     0x08

#define QRANDOM_STATUS_READY    0x01
#define QRANDOM_CONTROL_ENABLE  0x01

struct qrandom_device {
    struct pci_dev *pdev;
    void __iomem *regs;
    struct miscdevice miscdev;
    struct mutex lock;
};

static ssize_t qrandom_read(struct file *file,
                            char __user *buffer,
                            size_t count,
                            loff_t *ppos)
{
    struct miscdevice *misc = file->private_data;
    struct qrandom_device *qr =
        container_of(misc, struct qrandom_device, miscdev);

    size_t copied = 0;
    ssize_t ret;

    if (count == 0)
        return 0;

    if (mutex_lock_interruptible(&qr->lock))
        return -ERESTARTSYS;

    while (copied < count) {
        u32 value;
        size_t chunk;

        if (!(readl(qr->regs + QRANDOM_REG_STATUS) &
              QRANDOM_STATUS_READY)) {
            ret = copied ? copied : -EIO;
            goto out;
        }

        value = readl(qr->regs + QRANDOM_REG_DATA);
        chunk = min_t(size_t, count - copied, sizeof(value));

        if (copy_to_user(buffer + copied, &value, chunk)) {
            ret = copied ? copied : -EFAULT;
            goto out;
        }

        copied += chunk;
    }

    ret = copied;

out:
    mutex_unlock(&qr->lock);
    return ret;
}

static const struct file_operations qrandom_fops = {
    .owner = THIS_MODULE,
    .read = qrandom_read,
    .llseek = noop_llseek,
};

static int qrandom_probe(struct pci_dev *pdev,
                         const struct pci_device_id *id)
{
    struct qrandom_device *qr;
    int ret;

    dev_info(&pdev->dev, "qrandom PCI device detected\n");

    ret = pci_enable_device_mem(pdev);
    if (ret)
        return ret;

    ret = pci_request_regions(pdev, "qrandom");
    if (ret)
        goto err_disable_device;

    if (pci_resource_len(pdev, 0) < 0x10) {
        ret = -EINVAL;
        goto err_release_regions;
    }

    qr = devm_kzalloc(&pdev->dev, sizeof(*qr), GFP_KERNEL);
    if (!qr) {
        ret = -ENOMEM;
        goto err_release_regions;
    }

    qr->pdev = pdev;
    mutex_init(&qr->lock);

    qr->regs = pci_iomap(pdev, 0, 0);
    if (!qr->regs) {
        ret = -ENOMEM;
        goto err_release_regions;
    }

    pci_set_drvdata(pdev, qr);

    /* Enable the custom qrandom device. */
    writel(QRANDOM_CONTROL_ENABLE,
           qr->regs + QRANDOM_REG_CONTROL);

    if (!(readl(qr->regs + QRANDOM_REG_STATUS) &
          QRANDOM_STATUS_READY)) {
        dev_err(&pdev->dev, "qrandom device is not ready\n");
        ret = -EIO;
        goto err_unmap;
    }

    qr->miscdev.minor = MISC_DYNAMIC_MINOR;
    qr->miscdev.name = "qrandom";
    qr->miscdev.fops = &qrandom_fops;
    qr->miscdev.parent = &pdev->dev;
    qr->miscdev.mode = 0666;

    ret = misc_register(&qr->miscdev);
    if (ret) {
        dev_err(&pdev->dev, "failed to register /dev/qrandom\n");
        goto err_disable_qrandom;
    }

    dev_info(&pdev->dev,
             "qrandom ready: /dev/qrandom registered\n");

    return 0;

err_disable_qrandom:
    writel(0, qr->regs + QRANDOM_REG_CONTROL);
err_unmap:
    pci_set_drvdata(pdev, NULL);
    pci_iounmap(pdev, qr->regs);
err_release_regions:
    pci_release_regions(pdev);
err_disable_device:
    pci_disable_device(pdev);
    return ret;
}

static void qrandom_remove(struct pci_dev *pdev)
{
    struct qrandom_device *qr = pci_get_drvdata(pdev);

    misc_deregister(&qr->miscdev);

    writel(0, qr->regs + QRANDOM_REG_CONTROL);

    pci_iounmap(pdev, qr->regs);
    pci_release_regions(pdev);
    pci_disable_device(pdev);

    pci_set_drvdata(pdev, NULL);

    dev_info(&pdev->dev, "qrandom device removed\n");
}

static const struct pci_device_id qrandom_pci_ids[] = {
    { PCI_DEVICE(QRANDOM_VENDOR_ID, QRANDOM_DEVICE_ID) },
    { }
};

MODULE_DEVICE_TABLE(pci, qrandom_pci_ids);

static struct pci_driver qrandom_driver = {
    .name = "qrandom",
    .id_table = qrandom_pci_ids,
    .probe = qrandom_probe,
    .remove = qrandom_remove,
};

module_pci_driver(qrandom_driver);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("qrandom project");
MODULE_DESCRIPTION("Custom PCIe randomness driver");
