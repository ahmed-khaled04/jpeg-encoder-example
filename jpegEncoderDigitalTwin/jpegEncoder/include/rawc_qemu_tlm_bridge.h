//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2021 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#pragma once
#include <vector>
#include "qemu_tlm.h"

class rawc_qemu_tlm_bridge {
    enum { MAX_IRQ_COUNT = 1024 };

  public:
    rawc_qemu_tlm_bridge();
    ~rawc_qemu_tlm_bridge();

    // Definition of TLM generic payload that is intentionally
    // decoupled from SystemC TLM name space so that SystemC
    // dependency can be eliminated from this library class.
    class generic_payload {
      private:
        unsigned long long dAddress;
        bool               dIsWrite;
        unsigned char     *dData;
        unsigned int       dLength;

      public:
        // TLMGP-like accessors
        void set_address( unsigned long long address) { dAddress = address; }
        void set_data_ptr( unsigned char *data){ dData = data; }
        void set_data_length( unsigned int length ){ dLength = length; }
        void set_is_write( bool isWrite ){ dIsWrite = isWrite; }
        void set_write(){ dIsWrite = true; }
        void set_read(){ dIsWrite = false; }

        unsigned long long get_address() const { return dAddress; }
        unsigned char     *get_data_ptr() const { return dData; }
        unsigned int       get_data_length() const { return dLength; }
        bool               is_write() const { return dIsWrite; }
        bool               is_read() const { return dIsWrite == false; }
    };
 
    void sendInterruptToVm( unsigned int index, bool value ) {
        if( index < MAX_IRQ_COUNT ){
            irq_array[index] = value;
            irq_changed_list.push_back(index);
        }
    }

    static rawc_qemu_tlm_bridge *theBridge();

    void waitForYieldFromVm();
    void yieldToVm();

  generic_payload &getGenericPayload(){ return dTrans; }

private:
  generic_payload dTrans;
  bool *irq_array; // index is irq number, value is irq value (0 or 1)
  std::vector<uint32_t> irq_changed_list; // list of irq numbers that were changed

public:
  void setup_payload(unsigned long long address, unsigned char* data, unsigned long length, bool isWrite, bool isDebug, thirdp_wresp_t* ret);
  bool update_status(status_t &status);
  bool stop_flag;
  bool read_write_flag;

};
