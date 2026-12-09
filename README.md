# Qrandom-Project
A custom virtual PCIe random-number device implemented in QEMU, with a Linux kernel driver exposing random data through /dev/qrandom.


# QRANDOM

A custom virtual PCIe random-number device developed using QEMU and a Linux kernel PCI driver.


# Overview

qrandom is a systems programming project that explores the interaction between virtual hardware and the Linux kernel.

The project implements a custom PCIe device inside QEMU and a corresponding Linux kernel driver that exposes the device's random-byte output through /dev/qrandom.

The project demonstrates how a custom virtual hardware device can communicate with a Linux guest operating system and provide a userspace interface.


# Technologies

C

Linux Kernel Development

QEMU

KVM

PCI Express

Memory-Mapped I/O (MMIO)

Ubuntu Linux


# Implementation

Custom QEMU PCIe device.

Custom Linux PCI driver.

Register-based MMIO communication.

Userspace character-device interface.

Random-byte generation through QEMU's cryptographic random-byte API.


# Demonstration

**Check PCI device detection:**

lspci -nn | grep 1234:11e9

**Check the device interface:**

ls -l /dev/qrandom

**Read 32 random bytes:**

head -c 32 /dev/qrandom | xxd


# Project Status

Prototype implementation. The device and driver are designed to demonstrate a custom PCIe-to-Linux-userspace data path.


# Future Improvements

Improve device error reporting.

Add more robust device lifecycle handling.

Evaluate performance and throughput.

Investigate entropy quality and security properties.

***Disclaimer***

qrandom is an educational prototype, not a security-audited replacement for /dev/urandom.
