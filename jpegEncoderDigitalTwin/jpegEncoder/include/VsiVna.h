//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2021 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiVna_h_
#define _VsiVna_h_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif 

//----------------------------------------------------------------------------
// VNA meta-data definition header
//
// General layout scheme for skb->cb[48] and how it carries VNA meta-data:
/*

       byte            @byte
       content         offset
    +---------------+          ---
    | Reserved for  |  [0]      ^
    |    struct     |           |
    | skb_vnet_hdr  |           |
    |               |           |
    |               |           |
    |               |           |
    |               |          12 bytes
    |               |           |
    |               |           |
    |               |           |
    |               |           |
    |               |           V
    +---------------+          ---
    | VNA_* opcode  |  [12]     1 byte  of opcode
    +---------------+          ---
    |    0x5A       |  [13]     ^
    |    0xC3       |          3 bytes of "magic #"
    |    0xA5       |           V
    +---------------+          ---
    | opcode arg    |  [16]      ^   NOTE: 8 byte aligned to allow direct
    |               |           |    pointer casting a.k.a. zero-copy access.
    |               |           |
    |               |           |
          .                     |
          .                    32 bytes available per opcode
          .                     |
    |               |           |
    |               |           |
    |               |           |
    |               |           V
    +---------------+          ---
                       [48]
*/

//---------------------------------------------------------
// VNA opcodes
//---------------------------------------------------------

typedef enum {
    VNA_IFG           = 0xA1,
    VNA_SIM_TIME      = 0xA2,
    VNA_CTRL_SIM_TIME = 0xA3,
    VNA_PORT_DISABLED = 0xA4,

    VNA_MAGIC = 0xA5C35A00
} VnaOpcode;

//---------------------------------------------------------
// vnaOpcodeStr() - Helper function for printing out VNA opcodes.
//---------------------------------------------------------

static inline const char *vnaOpcodeStr( uint32_t vnaOpcode ){
    switch( (VnaOpcode)(vnaOpcode&0xff) ){
        case VNA_IFG:           return "VNA_IFG";
        case VNA_SIM_TIME:      return "VNA_SIM_TIME";
        case VNA_CTRL_SIM_TIME: return "VNA_CTRL_SIM_TIME";
        case VNA_PORT_DISABLED: return "VNA_PORT_DISABLED";
        default:                return "Huh ?";
    }
}

//____________________                                          ______________
// struct VnaMetaData \________________________________________/ johnS 6-15-16
//----------------------------------------------------------------------------
//
// skb->cb[48] array "helper overlay" structure
//
// This is a convenience struct that can be used to downcast an skb->cb[48]
// unsigned char array pointer to conveniently pick off VNA meta-data opcodes
// and data fields/payloads.

typedef struct {
    uint8_t reserved[12];

    uint32_t vnaOpcode;  // Includes VNA_* opcode in lower 8 bits and
                         // VNA_MAGIC in upper 24 bits.

    // (Note alignment on 8 byte boundary)
    union {
        uint64_t vnaArg;         // VNA argument (usage depends on opcode)
        uint8_t  vnaPayload[32]; // We can have up to 32 bits of VNA payload
                                 // as an alternative to vnaArg.
    };
} VnaMetaData; 

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif // _VsiVna_h_
