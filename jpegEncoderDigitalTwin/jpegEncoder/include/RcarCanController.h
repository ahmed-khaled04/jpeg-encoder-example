//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2021 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _RcarCanController_h
#define _RcarCanController_h

#include <stdio.h>
#include <inttypes.h>

//_________________________                                     ______________
// class RcarCanController \___________________________________/ johnS 4-12-20
//----------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// Title: class RcarCanController: Simple, minimal RCAR CAN controller model
// ---------------------------------------------------------------------------
//
// This model makes no attempt to provide full functionality of the Renesas
// RCAR CAN controller model. It is just a simple register model that provides
// minimal functionality to support state changes associated with simple CAN TX
// and RX exchanges associated with the Linux RCAR driver.
//
// Idea is to "fake out" the Linux driver into thinking it is fully functioning
// in one of the TX and RX FIFO modes for CAN frame exchange.
//
// It provices a simple "helper class" of the RCAN CAN controller's register
// model to facilitate receiving TX CAN transactions from the VM side and
// propagating them elsewhere in the Veloce PAVE360 backplane's TLM fabric and
// conversely receiving RX CAN transactions from the fabric and propagating
// them back to the VM side.
//
// This class is designed to be used in conjunction with *class
// RcarCanLoopbackProxy* (or other future TLM proxies) which is a TLM-2.0
// compliant proxy designed to be connected between the VM based on HyCon
// ~TLM bridge~ and the rest of the Veloce PAVE360 backplane's TLM fabric.
// ---------------------------------------------------------------------------

class RcarCanController {

  public:
    // Minimal set of selected register labels specified as their offsets from
    // the RCAR CAN driver's base address.
    typedef enum {
        // TX/RX Mailbox
        TX_MB_IDS       = 0x380,
        TX_MB_DLC       = 0x385,
        TX_MB_DAT_7_0   = 0x386,
        TX_MB_DAT_15_8  = 0x387,
        TX_MB_DAT_23_16 = 0x388,
        TX_MB_DAT_31_24 = 0x389,
        TX_MB_DAT_39_32 = 0x38A,
        TX_MB_DAT_47_40 = 0x38B,
        TX_MB_DAT_55_48 = 0x38C,
        TX_MB_DAT_63_56 = 0x38D,

        RX_MB_IDS       = 0x3C0,
        RX_MB_DLC       = 0x3C5,
        RX_MB_DAT_7_0   = 0x3C6,
        RX_MB_DAT_15_8  = 0x3C7,
        RX_MB_DAT_23_16 = 0x3C8,
        RX_MB_DAT_31_24 = 0x3C9,
        RX_MB_DAT_39_32 = 0x3CA,
        RX_MB_DAT_47_40 = 0x3CB,
        RX_MB_DAT_55_48 = 0x3CC,
        RX_MB_DAT_63_56 = 0x3CD,

        C0CTLR  = 0x840,
        C0STR   = 0x842,
        C0RFCR  = 0x848,
        C0RFPCR = 0x849,
        C0TFCR  = 0x84A,
        C0TFPCR = 0x84B,
        C0IER   = 0x860,
        C0ISR   = 0x861

    } RegisterKind;

    enum { CAN_DATA_MAX_BYTES = 8 };

    typedef struct {
        uint32_t id; // ID[11]:EID[18]
        uint8_t dlc; // Data num bytes
        uint8_t data[CAN_DATA_MAX_BYTES]; // Payload
    } CanFrame;

    typedef void (*TxCanFrameCallback)(
        void *context, const CanFrame &txCanFrame );

  private:
    // This defines the full set of registers as an array of values and names.
    typedef struct {
        unsigned regValue;
        unsigned regMask;
        const char *regName;
    } RegisterType;

    RegisterType dRegisterArray[0x1000];
    FILE *dLogFp;

    TxCanFrameCallback dTxCanFrameCallback;
    void *dTxCanFrameCallbackContext;

    void updateRegValue( RegisterKind kind, unsigned value );

  public:
    //-------------------------------------------
    // Constructors/Destructors

    RcarCanController( FILE *logFp = NULL );
    ~RcarCanController();

    void dispatcherLoop();
    void registerTxCanFrameCallback(
        TxCanFrameCallback txCanFrameCallback, void *context );

    void sendRxCanFrame( const CanFrame &rxCanFrame );

    //-------------------------------------------
    // Accessors

    const char *getRegName( RegisterKind kind ) const {
        return dRegisterArray[(unsigned)kind].regName; }

    unsigned getRegValue( RegisterKind kind ) const {
        unsigned index = (unsigned)kind;
#ifdef DEBUG
        if( dLogFp ){
            fprintf( dLogFp, "%s INFO:     Reading  value=%08X on %04X (%s)\n",
                "            ", dRegisterArray[index].regValue,
                index, dRegisterArray[index].regName );
            fflush( dLogFp );
        }
#endif
        return dRegisterArray[index].regValue; }

    void setAndPrintRegValue( RegisterKind kind, unsigned value ){
        unsigned index = (unsigned)kind;
        setRegValue( index, value );
#ifdef DEBUG
        printValueUpdate( index );
#endif
    }

  private:
    void setRegValue( unsigned index, unsigned value ){
        dRegisterArray[index].regValue = value & dRegisterArray[index].regMask;
    }

    //-------------------------------------------
    // Helpers

  private:
    void resetIrq();
    void printValueUpdate( unsigned index ){
        if( dLogFp ){
            fprintf( dLogFp, "%s INFO:     Updating value=%08X on %04X (%s)\n",
                "            ", dRegisterArray[index].regValue,
                index, dRegisterArray[index].regName );
            fflush( dLogFp );
        }
    }

    //-------------------------------------------
    // Error handlers
};

#endif // _RcarCanController_h
