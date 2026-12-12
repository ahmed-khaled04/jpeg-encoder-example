#ifndef VSI_CAN_FD_TLM_MONITOR_H
#define VSI_CAN_FD_TLM_MONITOR_H

#include "VsiTlmMonitor.h"
#include "VsiCanFdMonitor.h"

#include <memory>

class VsiCanFdTlmMonitor: public VsiTlmMonitor
{
  private:
    std::unique_ptr<VsiCanFdMonitor> dCanFdMonitor;

  public:
    VsiCanFdTlmMonitor(sc_module_name name);
    ~VsiCanFdTlmMonitor();

    void write(const tlm::tlm_generic_payload& trans) override;
    VsiCanFdMonitor* getCanFdMonitor() const { return dCanFdMonitor.get(); }
    void enableSnooping(bool enable);
    void enableLogging(bool enable) override;
};

#endif // VSI_CAN_FD_TLM_MONITOR_H
