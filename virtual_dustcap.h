#pragma once

#include "libindi/defaultdevice.h"

class VirtualDustCap : public INDI::DefaultDevice {
public:
  VirtualDustCap();
  virtual ~VirtualDustCap() = default;

  virtual bool initProperties() override;
  virtual bool updateProperties() override;
  virtual void ISGetProperties(const char *dev) override;
  virtual bool ISNewText(const char *dev, const char *name, char *texts[],
                         char *names[], int n) override;
  virtual bool ISNewSwitch(const char *dev, const char *name, ISState *states,
                           char *names[], int n) override;
  virtual bool ISSnoopDevice(XMLEle *root) override;

protected:
  virtual bool Connect() override;
  virtual bool Disconnect() override;
  virtual const char *getDefaultName() override;

private:
  // Properties
  ISwitch CapS[2];
  ISwitchVectorProperty CapSP;

  IText FilterWheelT[2];
  ITextVectorProperty FilterWheelTP;

  // Internal state
  std::string targetDevice;
  std::string targetFilter;
  int darkSlot;

  void checkDustCap();
};
