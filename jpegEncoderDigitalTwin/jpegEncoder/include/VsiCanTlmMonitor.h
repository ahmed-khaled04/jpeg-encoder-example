#ifndef __VsiCanTlmMonitor_h
#define __VsiCanTlmMonitor_h

#include "VsiTlmMonitor.h"
#include "VsiCanMonitor.h"

#include <memory>

class VsiCanTlmMonitor: public VsiTlmMonitor
{
  private:
    std::unique_ptr<VsiCanMonitor> dCanMonitor;

  public:
    VsiCanTlmMonitor( sc_module_name name );
    ~VsiCanTlmMonitor();

    void write(const tlm::tlm_generic_payload& trans) override;
    VsiCanMonitor* getCanMonitor() const { return dCanMonitor.get(); }
    void enableSnooping(bool enable);
    void enableLogging(bool enable) override;
};

#endif // __VsiCanTlmMonitor_h