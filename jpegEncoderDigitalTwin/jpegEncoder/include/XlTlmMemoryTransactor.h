//============================================================================
// @(#) $Id: XlTlmMemoryTransactor.h 2013 2022-05-08 06:17:20Z jstickle $
//============================================================================

//--------------------------------------------------------------------------//
// Siemens EDA                                                              //
// Unpublished work. (C) Copyright 2021 Siemens                             //
//                                                                          //
// This material contains trade secrets or otherwise confidential           //
// information owned by Siemens Industry Software Inc. or its affiliates    //
// (collectively, "SISW"), or its licensors. Access to and use of this      //
// information is strictly limited as set forth in the Customer's           //
// applicable agreements with SISW.                                         //
//                                                                          //
// This material (reprints of pages, PDFs, complete code examples) may not  //
// be copied, distributed, or otherwise disclosed outside of the Customer’s //
// facilities without the express written permission of SISW, and may not   //
// be used in any way not expressly authorized by SISW.                     //
//--------------------------------------------------------------------------//

#ifndef _XlTlmMemoryTransactor_h
#define _XlTlmMemoryTransactor_h

#include <string>
#include <stdio.h>
#include "XlTlmConduitPkg.h"

using std::string;

//________________________________________                  _________________
// class XlTlmMemoryTransactorReadHandler \________________/ johnS 10-23-2008
//
// This defines the base class for a memory transactor bulk read handler.
// A point to an application class derived this this one must be passed
// to the bulk read function.
//
// The application must provide its own polymorphic version of this function.
//---------------------------------------------------------------------------

class XlTlmMemoryTransactorReadHandler {

  public:
    virtual ~XlTlmMemoryTransactorReadHandler(){}
};

//_____________________________                             _________________
// class XlTlmMemoryTransactor \___________________________/ johnS 10-23-2008
//---------------------------------------------------------------------------

class XlTlmMemoryTransactor {
  public:
    XlTlm::XlTlmTargetConduit<XlTlmMemoryTransactor> backDoorTargetSocket;

  private:
    unsigned long long dMemoryDepth;
    unsigned dMemoryWidth;
    unsigned dPayloadWidth;

    // Extra data members to handle "4B for memories" issue
    // (see comments in XlTlmMemoryTransactor.cxx)
    unsigned long long dLastWriteDataByteAddress;
    svBitVecVal *dLastWriteData;

    // Reusable generic payload transaction.
    tlm::tlm_generic_payload dTrans;

  protected:
    unsigned dBytesPerWord;

  private:
    unsigned long long dBaseByteAddress;

    static unsigned char *dFileBuffer; // Used for loadFromFile()/unloadToFile()
    static unsigned long long dAlignedStorageNumBytes;
    static svBitVecVal *dAlignedStorage;

    //---------------------------------------------------------
    // nbTransportBw()
    // 
    // Socket callback functions (backward path on backDoorTargetSocket)
    //---------------------------------------------------------

    // Backward path on backDoorTargetSocket is not used.
    tlm::tlm_sync_enum nbTransportBw(
        tlm::tlm_generic_payload &trans, tlm::tlm_phase &phase
        /*, unsigned long long *delay*/ )
    {   errorUnimplementedSocketFunction( "::nbTransportBw()",
            __LINE__, __FILE__ ); return tlm::TLM_COMPLETED; }

    void store4BForMemoriesLastWriteData(
        unsigned long long byteAddress,
        unsigned long long endByteAddress,
        const svBitVecVal *data );

  public:
    unsigned long long bytesToWords( unsigned long long bytes ) const {
        return ((bytes+(unsigned long long)dBytesPerWord)-1)
            / (unsigned long long)dBytesPerWord; }

    unsigned long long wordsToBytes( unsigned long long words ) const {
        return words * (unsigned long long)dBytesPerWord; }

  protected:
    int checkAddressRange(
        unsigned long long byteAddress,
        unsigned long long numBytes,
        const char *op ) const;

    int checkMemoryConfig( unsigned memoryWidth, unsigned payloadWidth ) const;

  public:
    //---------------------------------------------------------
    // Constructors/Destructors

    XlTlmMemoryTransactor();
    virtual ~XlTlmMemoryTransactor();

    void connect( const char *transactorPath );

    //---------------------------------------------------------
    // Accessors
    
    unsigned long long lastWriteDataByteAddress(){
        return dLastWriteDataByteAddress; }
    const svBitVecVal *lastWriteData() { return dLastWriteData; }

    //---------------------------------------------------------
    // Accessor to learn dimensions of HDL-side memory
    //
    // This function queries the dimensions of the HDL-side
    // memory.

    void learn(
        unsigned long long *memoryDepth, // output: Memory depth (in words)
        unsigned *memoryWidth,           // output: Memory width (in bits)
        unsigned *payloadWidth ) const;  // output: Back door function
                                         //         payload width (in bits)

    unsigned getPayloadWidth() const { return dPayloadWidth; }

    //---------------------------------------------------------
    // Configure/query base address for back-door accesses.
    //
    // This allows the memory transactor to be configured to occupy any area
    // in a larger memory space and a full back-door address within that larger
    // space can be given to the fill()/load()/unload() calls. The base address
    // is automatically subtracted from the given address for these operations.
    // By default it is initialized to 0 on construction for the case when
    // this feature (programmable base address) is not used.

    void setBaseAddress( unsigned long long baseByteAddress ) {
        dBaseByteAddress = baseByteAddress; }
    unsigned long long getBaseAddress() const { return dBaseByteAddress; }

    //---------------------------------------------------------
    // Method: ::fill()
    //
    // Back door fill memory with data pattern
    //
    // This function fills the specified number of bytes of
    // memory with the given data word. The data word is assumed
    // to specify the pattern to be loaded into each memory location
    // of the spanned range indicated by byteAddress and numBytes.
    //
    // Two variations: One for *svBitVecVal[]* payload and one for
    // *unsigned char []*
    //---------------------------------------------------------

    void fill(
            unsigned long long byteAddress, unsigned long long numBytes,
            const svBitVecVal *data ) {
        fill( byteAddress, numBytes,
            reinterpret_cast<const unsigned char *>(data) );
    }

    void fill(
        unsigned long long byteAddress, unsigned long long numBytes,
        const unsigned char *data );

    //---------------------------------------------------------
    // Method: ::load()
    //
    // Back door load memory from data array
    //
    // This function loads the specified number of bytes
    // of the given data at the specified starting address
    // location in memory. Data is specified as a canonical
    // array of packed unsigned integers.
    //---------------------------------------------------------

    virtual void load(
        unsigned long long byteAddress, // input: Starting load address.
        unsigned long long numBytes,    // input: Number of bytes to load.
        const svBitVecVal *data )       // input: Array of data to be loaded.
    {
        load( byteAddress, numBytes,
            reinterpret_cast<const unsigned char *>(data) );
    }

    virtual void load(
        unsigned long long byteAddress, // input: Starting load address.
        unsigned long long numBytes,    // input: Number of bytes to load.
        const unsigned char *data );    // input: Array of data to be loaded.

    //---------------------------------------------------------
    // Back door unload memory to data array
    //
    // This function unloads the specified number of bytes
    // at the specified starting address location in memory.
    // into the given data array. Data is specified as a canonical
    // array of packed unsigned integers.
    //---------------------------------------------------------

    virtual void unload(
        unsigned long long byteAddress, // input: Starting load address.
        unsigned long long numBytes,    // input: Number of bytes to unload.
        svBitVecVal *data )             // output: Target array for data
                                        //         to be unloaded
    {
        unload( byteAddress, numBytes,
        reinterpret_cast<unsigned char *>(data) );
    }

    virtual void unload(
        unsigned long long byteAddress, // input: Starting load address.
        unsigned long long numBytes,    // input: Number of bytes to unload.
        unsigned char *data );          // output: Target array for data

    //---------------------------------------------------------
    // Method: ::loadFromFile()
    //
    // See comments in XlMemoryTransactor.h for a description of this function.
    //---------------------------------------------------------

    virtual void loadFromFile(
        unsigned long long byteAddress, // input: Starting load address.
        unsigned long long numBytes,    // input: Number of bytes to load.
        FILE *fp );                     // input: File stream pointer
                                        //        of file to be loaded.

    //---------------------------------------------------------
    // Method: ::unloadToFile()
    //
    // See comments in XlMemoryTransactor.h for a description of this function.
    //---------------------------------------------------------

    virtual void unloadToFile(
        unsigned long long byteAddress, // input: Starting load address.
        unsigned long long numBytes,    // input: Number of bytes to unload.
        FILE *fp );                     // input: File stream pointer
                                        //         to be unloaded
  private:
    //------------------------------------------------------------------------
    // Base class virtual functions                            johnS 12-3-2013
    // ::alignedLoad()
    // ::alignedUnload()
    //
    // See XlMemoryTransactor.h for description.
    //------------------------------------------------------------------------

    virtual void alignedLoad(
        unsigned long long byteAddress, // input: Starting load address.
        unsigned long long numBytes,    // input: Number of bytes to load.
        const unsigned char *data );    // input: Array of data to be loaded.

    virtual void alignedUnload(
        unsigned long long byteAddress, // input: Starting load address.
        unsigned long long numBytes,    // input: Number of bytes to load.
        unsigned char *data );          // input: Array of data to be loaded.

    //---------------------------------------------------------
    // Error Handlers                           -- johnS 4-1-11
    //---------------------------------------------------------

    void errorOnTransport(
        const char *functionName, int line, const char *file ) const
    {   fprintf( stdout, "XLVIP-FATAL: "
            "Error on transport socket '%s' [line #%d of '%s'].\n",
            functionName, line, file ); }

    void errorUnimplementedSocketFunction( const char *functionName,
        int line, const char *file ) const
    {   fprintf( stdout, "XLVIP-FATAL: "
            "Attempted call on unimplemented socket function "
            "'%s' on target socket of class XlTlmConduit "
            "[line #%d of '%s'].\n", functionName, line, file ); }

    void errorOnTransportNotWrite(
        const char *functionName, int line, const char *file ) const
    {   fprintf( stdout, "XLVIP-FATAL: "
            "Error on transport socket '%s': expected a write "
            "[line #%d of '%s'].\n", functionName, line, file ); }

    void errorOnTransportPhase( const char *functionName,
        const char *expectedPhase, tlm::tlm_phase actualPhase,
        int line, const char *file ) const
    {   const char *actualPhaseStr;
        switch( actualPhase ){
            case tlm::UNINITIALIZED_PHASE:
                actualPhaseStr = "UNINITIALIZED_PHASE"; break;
            case tlm::BEGIN_REQ:  actualPhaseStr = "BEGIN_REQ";  break;
            case tlm::END_REQ:    actualPhaseStr = "END_REQ";    break;
            case tlm::BEGIN_RESP: actualPhaseStr = "BEGIN_RESP"; break;
            case tlm::END_RESP:   actualPhaseStr = "END_RESP";   break;
            default: actualPhaseStr = "UNINITIALIZED_PHASE"; break;
        }
        fprintf( stdout, "XLVIP-FATAL: "
            "phase error on transport socket '%s' "
            "expectedPhase=%s actualPhase=%s [line #%d of '%s'].\n",
            functionName, expectedPhase, actualPhaseStr, line, file );
    }
};

#endif // _XlTlmMemoryTransactor_h
