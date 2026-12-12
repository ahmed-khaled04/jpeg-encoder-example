//--------------------------------------------------------------------------//
//  Mentor Graphics, Corp.                                                  //
//                                                                          //
//  (C) Copyright, Mentor Graphics, Corp. 2018-2020                         //
//  All Rights Reserved                                                     //
//  Licensed Materials - Property of Mentor Graphics, Corp.                 //
//                                                                          //
//  No part of this file may be reproduced, stored in a retrieval system,   //
//  or transmitted in any form or by any means --- electronic, mechanical,  //
//  photocopying, recording, or otherwise --- without prior written         //
//  permission of Mentor Graphics, Corp.                                    //
//                                                                          //
//  WARRANTY:                                                               //
//  Use all material in this file at your own risk. Mentor Graphics, Corp.  //
//  makes no claims about any material contained in this file.              //
//--------------------------------------------------------------------------//

#pragma once

#include <stdio.h>
#include <sys/types.h>
#include <unistd.h>
#include <sys/mman.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

class rawc_qemu_shared_mem {
  
 public:
    // Constructor/destructor
    rawc_qemu_shared_mem();    
    ~rawc_qemu_shared_mem();    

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

    // callbacks
    void transport(generic_payload& trans);

    static rawc_qemu_shared_mem *theSharedMem();
};
