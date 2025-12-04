#include "virtual_dustcap.h"
#include <cstring>
#include <libindi/indidevapi.h>
#include <libindi/lilxml.h>
#include <memory>

// We declare an auto pointer to the driver.
std::unique_ptr<VirtualDustCap> driver;

VirtualDustCap::VirtualDustCap() {
  setVersion(1, 0);
  darkSlot = -1;
}

const char *VirtualDustCap::getDefaultName() { return "Virtual Dust Cap"; }

bool VirtualDustCap::initProperties() {
  INDI::DefaultDevice::initProperties();

  // Cap Property
  IUFillSwitch(&CapS[0], "OPEN", "Open", ISS_OFF);
  IUFillSwitch(&CapS[1], "CLOSE", "Close", ISS_ON);
  IUFillSwitchVector(&CapSP, CapS, 2, getDeviceName(), "CAP_CONNECT",
                     "Connection", "Main Control", IP_RW, ISR_1OFMANY, 60,
                     IPS_IDLE);

  // Filter Wheel Target Property
  IUFillText(&FilterWheelT[0], "FILTER_WHEEL_NAME", "Filter Wheel Name",
             "Filter Simulator");
  IUFillText(&FilterWheelT[1], "FILTER_NAME", "Dark Filter Name", "Dark");
  IUFillTextVector(&FilterWheelTP, FilterWheelT, 2, getDeviceName(),
                   "TARGET_FILTER_WHEEL", "Filter Wheel Target", "Main Control",
                   IP_RW, 60, IPS_IDLE);

  return true;
}

bool VirtualDustCap::updateProperties() {
  INDI::DefaultDevice::updateProperties();

  if (isConnected()) {
    defineProperty(&CapSP);
    defineProperty(&FilterWheelTP);

    // Start snooping
    targetDevice = FilterWheelT[0].text;
    targetFilter = FilterWheelT[1].text;
    IDSnoopDevice(targetDevice.c_str(),
                  nullptr); // Snoop everything from target device
  } else {
    deleteProperty(CapSP.name);
    deleteProperty(FilterWheelTP.name);
  }

  return true;
}

bool VirtualDustCap::Connect() { return true; }

bool VirtualDustCap::Disconnect() { return true; }

void VirtualDustCap::ISGetProperties(const char *dev) {
  INDI::DefaultDevice::ISGetProperties(dev);
}

bool VirtualDustCap::ISNewText(const char *dev, const char *name, char *texts[],
                               char *names[], int n) {
  if (dev != nullptr && strcmp(dev, getDeviceName()) == 0) {
    if (strcmp(name, FilterWheelTP.name) == 0) {
      IUUpdateText(&FilterWheelTP, texts, names, n);

      // Update snooping if target device changed
      if (strcmp(targetDevice.c_str(), FilterWheelT[0].text) != 0) {
        // removeSnoopDevice is not available, just add new one
        targetDevice = FilterWheelT[0].text;
        IDSnoopDevice(targetDevice.c_str(), nullptr);
      }
      targetFilter = FilterWheelT[1].text;

      // Reset dark slot as filter name or device might have changed
      darkSlot = -1;

      FilterWheelTP.s = IPS_OK;
      IDSetText(&FilterWheelTP, nullptr);
      return true;
    }
  }

  return INDI::DefaultDevice::ISNewText(dev, name, texts, names, n);
}

bool VirtualDustCap::ISNewSwitch(const char *dev, const char *name,
                                 ISState *states, char *names[], int n) {
  if (dev != nullptr && strcmp(dev, getDeviceName()) == 0) {
    if (strcmp(name, CapSP.name) == 0) {
      IUUpdateSwitch(&CapSP, states, names, n);
      CapSP.s = IPS_OK;
      IDSetSwitch(&CapSP, nullptr);
      return true;
    }
  }

  return INDI::DefaultDevice::ISNewSwitch(dev, name, states, names, n);
}

bool VirtualDustCap::ISSnoopDevice(XMLEle *root) {
  // Check if this is from our target device
  const char *devName = findXMLAttValu(root, "device");
  if (!devName || targetDevice != devName) {
    return INDI::DefaultDevice::ISSnoopDevice(root);
  }

  const char *propName = findXMLAttValu(root, "name");
  const char *rootTag = tagXMLEle(root);

  // Check for FILTER_SLOT (Number)
  if ((strcmp(rootTag, "setNumberVector") == 0 ||
       strcmp(rootTag, "defNumberVector") == 0) &&
      strcmp(propName, "FILTER_SLOT") == 0) {
    for (XMLEle *ep = nextXMLEle(root, 1); ep != nullptr;
         ep = nextXMLEle(root, 0)) {
      const char *epTag = tagXMLEle(ep);
      if (strcmp(epTag, "oneNumber") == 0 || strcmp(epTag, "defNumber") == 0) {
        const char *name = findXMLAttValu(ep, "name");
        if (name && strcmp(name, "FILTER_SLOT_VALUE") == 0) {
          const char *val = pcdataXMLEle(ep);
          if (val) {
            int currentSlot = atoi(val);

            if (darkSlot != -1 && currentSlot == darkSlot) {
              // Close Cap
              IUResetSwitch(&CapSP);
              CapS[0].s = ISS_OFF;
              CapS[1].s = ISS_ON;
              CapSP.s = IPS_OK;
              IDSetSwitch(&CapSP, nullptr);
            } else {
              // Open Cap
              IUResetSwitch(&CapSP);
              CapS[0].s = ISS_ON;
              CapS[1].s = ISS_OFF;
              CapSP.s = IPS_OK;
              IDSetSwitch(&CapSP, nullptr);
            }
          }
        }
      }
    }
  }
  // Check for FILTER_NAME (Text) to find our dark slot
  else if (strcmp(rootTag, "defTextVector") == 0 &&
           strcmp(propName, "FILTER_NAME") == 0) {
    int slotIndex = 1;
    for (XMLEle *ep = nextXMLEle(root, 1); ep != nullptr;
         ep = nextXMLEle(root, 0)) {
      const char *epTag = tagXMLEle(ep);
      if (strcmp(epTag, "defText") == 0) {
        const char *val = pcdataXMLEle(ep);
        if (val && targetFilter == val) {
          darkSlot = slotIndex;
        }
        slotIndex++;
      }
    }
  }

  return INDI::DefaultDevice::ISSnoopDevice(root);
}

// C Interface for INDI
extern "C" {
void ISGetProperties(const char *dev) {
  if (!driver)
    driver.reset(new VirtualDustCap());
  driver->ISGetProperties(dev);
}

void ISNewSwitch(const char *dev, const char *name, ISState *states,
                 char *names[], int n) {
  if (driver)
    driver->ISNewSwitch(dev, name, states, names, n);
}

void ISNewText(const char *dev, const char *name, char *texts[], char *names[],
               int n) {
  if (driver)
    driver->ISNewText(dev, name, texts, names, n);
}

void ISNewNumber(const char *dev, const char *name, double *values,
                 char *names[], int n) {
  if (driver)
    driver->ISNewNumber(dev, name, values, names, n);
}

void ISNewBLOB(const char *dev, const char *name, int *sizes, int *blobsizes,
               char *blobs[], char *formats[], char *names[], int n) {
  if (driver)
    driver->ISNewBLOB(dev, name, sizes, blobsizes, blobs, formats, names, n);
}

void ISSnoopDevice(XMLEle *root) {
  if (driver)
    driver->ISSnoopDevice(root);
}
}
