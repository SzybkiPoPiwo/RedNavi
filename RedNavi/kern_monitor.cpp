// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Mateusz Bierowiec and RedNavi contributors
//
// RedNaviMonitor: the HID device macOS sets the brightness through (rn_monitor.h). A report is answered at once from the value kept here; a thread of its own
// passes the newest value on, because one DDC/CI message takes the monitor about 60 ms and a slider sends many.
#include <IOKit/IOLib.h>
#include <IOKit/IOService.h>
#include <IOKit/IOWorkLoop.h>
#include <IOKit/IOInterruptEventSource.h>
#include <IOKit/IOBufferMemoryDescriptor.h>
#include <IOKit/hid/IOHIDDevice.h>
#include "rn_monitor.h"

static_assert(sizeof(IOHIDDevice) == 0xd0, "IOHIDDevice of the running system is 0xd0 bytes");

class RedNaviMonitor : public IOHIDDevice {
    OSDeclareDefaultStructors(RedNaviMonitor)
    IOWorkLoop *hidLoop {nullptr}, *sendLoop {nullptr};      // sendLoop's thread waits for the monitor: nothing else may run on it
    IOInterruptEventSource *send {nullptr};
    IOLock *lock {nullptr};
    uint32_t level {0}, sent {0}, count {0}, failed {0};
    uint16_t top {0};
    volatile bool gone {false};

    static void sendAction(OSObject *owner, IOInterruptEventSource *, int) { static_cast<RedNaviMonitor *>(owner)->sendNewest(); }
    void sendNewest();

public:
    static RedNaviMonitor *one;
    char name[16] {};
    uint16_t vendor {0}, product {0};

    bool prepare(uint16_t value, uint16_t max);
    void changed(uint16_t value);
    void free() APPLE_KEXT_OVERRIDE;
    void stop(IOService *provider) APPLE_KEXT_OVERRIDE;
    IOWorkLoop *getWorkLoop() const APPLE_KEXT_OVERRIDE { return hidLoop; }
    IOReturn newReportDescriptor(IOMemoryDescriptor **descriptor) const APPLE_KEXT_OVERRIDE;
    IOReturn getReport(IOMemoryDescriptor *report, IOHIDReportType type, IOOptionBits options) APPLE_KEXT_OVERRIDE;
    IOReturn setReport(IOMemoryDescriptor *report, IOHIDReportType type, IOOptionBits options) APPLE_KEXT_OVERRIDE;
    OSString *newTransportString() const APPLE_KEXT_OVERRIDE { return OSString::withCString("DisplayPort"); }
    OSString *newProductString() const APPLE_KEXT_OVERRIDE { return OSString::withCString(name[0] ? name : "Monitor"); }
    OSNumber *newVendorIDNumber() const APPLE_KEXT_OVERRIDE { return OSNumber::withNumber(vendor, 32); }
    OSNumber *newProductIDNumber() const APPLE_KEXT_OVERRIDE { return OSNumber::withNumber(product, 32); }
};
OSDefineMetaClassAndStructors(RedNaviMonitor, IOHIDDevice)
RedNaviMonitor *RedNaviMonitor::one;

bool RedNaviMonitor::prepare(uint16_t value, uint16_t max) {
    top = max;
    level = sent = rn_monitor::toLevel(value, max);
    lock = IOLockAlloc();
    hidLoop = IOWorkLoop::workLoop();
    sendLoop = IOWorkLoop::workLoop();
    if (!lock || !hidLoop || !sendLoop) return false;
    send = IOInterruptEventSource::interruptEventSource(this, &RedNaviMonitor::sendAction);
    if (!send || sendLoop->addEventSource(send) != kIOReturnSuccess) return false;
    send->enable();
    return true;
}

void RedNaviMonitor::stop(IOService *provider) {
    gone = true;
    if (one == this) one = nullptr;
    if (send) { send->disable(); sendLoop->removeEventSource(send); }     // waits for sendNewest
    IOHIDDevice::stop(provider);
}

void RedNaviMonitor::free() {
    if (send) { sendLoop->removeEventSource(send); send->release(); send = nullptr; }
    if (sendLoop) { sendLoop->release(); sendLoop = nullptr; }
    if (hidLoop) { hidLoop->release(); hidLoop = nullptr; }
    if (lock) { IOLockFree(lock); lock = nullptr; }
    IOHIDDevice::free();
}

// On the thread of sendLoop, until the monitor has the newest value. It does not answer during a mode change: asked again for about six seconds.
void RedNaviMonitor::sendNewest() {
    uint32_t tries = 0;
    while (!gone && tries < 20) {
        IOLockLock(lock);
        const uint32_t want = level;
        const bool done = want == sent;
        IOLockUnlock(lock);
        if (done) return;
        const bool ok = rn_display_brightness(rn_monitor::toVcp(want, top));
        IOLockLock(lock);
        if (ok) { sent = want; count++; } else failed++;
        IOLockUnlock(lock);
        if (ok) tries = 0;
        else { tries++; IOSleep(300); }
        if (ok) setProperty("monitor-sent", static_cast<uint64_t>(want), 32);
        else setProperty("monitor-failed", static_cast<uint64_t>(failed), 32);
    }
}

// Somebody else set the monitor's brightness (property ddc-set): the slider follows.
void RedNaviMonitor::changed(uint16_t value) {
    IOLockLock(lock);
    level = sent = rn_monitor::toLevel(value, top);
    const uint16_t now = static_cast<uint16_t>(level);
    IOLockUnlock(lock);
    if (IOBufferMemoryDescriptor *m = IOBufferMemoryDescriptor::withBytes(&now, sizeof(now), kIODirectionInOut)) {
        handleReport(m, kIOHIDReportTypeInput);
        m->release();
    }
}

IOReturn RedNaviMonitor::newReportDescriptor(IOMemoryDescriptor **descriptor) const {
    *descriptor = IOBufferMemoryDescriptor::withBytes(rn_monitor::kReportDescriptor, sizeof(rn_monitor::kReportDescriptor), kIODirectionInOut);
    return *descriptor ? kIOReturnSuccess : kIOReturnNoMemory;
}

IOReturn RedNaviMonitor::getReport(IOMemoryDescriptor *report, IOHIDReportType type, IOOptionBits options) {
    if (!report || (type != kIOHIDReportTypeFeature && type != kIOHIDReportTypeInput) || (options & 0xffu)) return kIOReturnUnsupported;
    IOLockLock(lock);
    const uint16_t now = static_cast<uint16_t>(level);
    IOLockUnlock(lock);
    return report->writeBytes(0, &now, sizeof(now)) == sizeof(now) ? kIOReturnSuccess : kIOReturnNoSpace;
}

IOReturn RedNaviMonitor::setReport(IOMemoryDescriptor *report, IOHIDReportType type, IOOptionBits options) {
    uint16_t value = 0;
    if (!report || type != kIOHIDReportTypeFeature || (options & 0xffu)) return kIOReturnUnsupported;
    if (report->readBytes(0, &value, sizeof(value)) != sizeof(value) || value > rn_monitor::kFull) return kIOReturnBadArgument;
    IOLockLock(lock);
    level = value;
    IOLockUnlock(lock);
    if (!gone) send->interruptOccurred(nullptr, nullptr, 0);
    return kIOReturnSuccess;
}

bool rn_monitor_start(IOService *provider, const char *container, const char *name, uint16_t vendor, uint16_t product, uint16_t value, uint16_t max) {
    if (RedNaviMonitor::one || !max) return false;
    RedNaviMonitor *const m = OSTypeAlloc(RedNaviMonitor);
    if (!m) return false;
    bool ok = m->init(nullptr) && m->prepare(value, max);
    if (ok) {
        strlcpy(m->name, name, sizeof(m->name));
        m->vendor = vendor;
        m->product = product;
        m->setProperty("kUSBContainerID", container);
        ok = m->attach(provider);
        if (ok && !m->start(provider)) { m->detach(provider); ok = false; }
    }
    if (ok) RedNaviMonitor::one = m;
    m->release();                                            // the registry keeps it
    return ok;
}

void rn_monitor_changed(uint16_t value) { if (RedNaviMonitor::one) RedNaviMonitor::one->changed(value); }
