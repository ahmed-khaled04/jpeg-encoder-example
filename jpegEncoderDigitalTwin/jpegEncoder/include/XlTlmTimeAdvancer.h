//============================================================================
// @(#) $Id: XlTlmTimeAdvancer.h 694 2011-09-04 02:26:13Z jstickle $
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
    
#ifndef _XlTlmTimeAdvancer_h_
#define _XlTlmTimeAdvancer_h_

#include "svdpi.h"
#include "XlTlmConduitPkg.h"

#include "tlm.h"
#include "uvmc_xl_config.h"


//_______________________________                              _______________
// class XlTlmTimeAdvancerConfig \____________________________/ johnS 1-2-2013
//
// This is a time advancer transactor specific extension to the TLM generic
// payload that can be used as an ignorable extension to the generic payload
// transactions used by time advancer drivers.
//
// Specifically it can be used to query the time advancer static configuration
// (i.e. clock period in ns).
//----------------------------------------------------------------------------

class XlTlmTimeAdvancerConfig : public uvmc::uvmc_xl_config {

  public:
    // Static configurations are accessed via the generic payload in a
    // separate transaction whenever the static configuration (in this case
    // read-only) needs to be queried.
    //
    // Static configuration data payload layout LSWs -> MSWs:
    //     All of these are read-only - can only be queried
    //     [32] CLOCK_PERIOD_IN_PS
    //
    // Sideband configuration data payload layout LSWs -> MSWs:
    //     <NOTE: For this transactor sideband configs are not used.>

    XlTlmTimeAdvancerConfig()
      : uvmc::uvmc_xl_config (
          1*sizeof(unsigned),       // staticConfigNumBytes
          0 ) { }                   // sidebandConfigNumBytes (not used)

    //---------------------------------------------------------
    // Accessors

    // Configuration queries are always sent back via the return payload of
    // a static configuration update with identical layout.

    unsigned getClockPeriodInPs() const { return get_static_config( 0, 32 ); }
    void setClockPeriodInPs( unsigned clockPeriodInPs ) {
        set_static_config( clockPeriodInPs, 0, 32 ); }
};

//_________________________                                    _______________
// class XlTlmTimeAdvancer \__________________________________/ johnS 1-1-2013
//
// This class acts as a driver for the XlTlmTimeAdvancer.sv transactor.
//
// It uses an XL-TLM-Connect'ed TLM-2.0 target conduit to connect to the XRTL
// transactor.
//----------------------------------------------------------------------------

class XlTlmTimeAdvancer {

  private:
    XlTlm::XlTlmTargetConduit<XlTlmTimeAdvancer> advanceTargetSocket;

  protected:
    static XlTlmTimeAdvancer *dMe; // Singleton instance of "me".

    static unsigned dClockPeriodInNs;
    static unsigned dClockPeriodInPs;

    // Reusable generic payload transaction.
    tlm::tlm_generic_payload dTrans;

  private:
    svBitVecVal dDummyData; // To use for unused payload in TLP GP

    static void initializeClockPeriod();

  public:
    //---------------------------------------------------------
    // ::nsToClocks()
    // ::psToClocks()
    //
    // Convert ns or ps quantity to equivalent number of clocks based
    // on clock time period learned from the HDL transactor.
    //
    // For specified # ns or ps that are not an even multiple of clocks
    // periods, returned value will "snap" up to the multiple of clocks.
    //---------------------------------------------------------

    static unsigned long long nsToClocks( unsigned long long numNs ){
        if( dClockPeriodInNs == 0 ) initializeClockPeriod();
        return numNs==0 ? 0 : (numNs-1) / dClockPeriodInNs + 1; }

    static unsigned long long psToClocks( unsigned long long numPs ){
        if( dClockPeriodInPs == 0 ) initializeClockPeriod();
        return numPs==0 ? 0 : (numPs-1) / dClockPeriodInPs + 1; }

    XlTlmTimeAdvancer();
    virtual ~XlTlmTimeAdvancer();

    virtual void connect( const char *hdlXactorPath );

  protected:
    virtual void getClockPeriodInPs();
    virtual void advance( unsigned long long numClocks );

  public:
    static void advanceClocks( unsigned long long numClocks ) {
        dMe->advance( numClocks ); }

    static void advanceNs( unsigned long long numNs ){
        advanceClocks( nsToClocks(numNs) ); }
    static void advancePs( unsigned long long numPs ){
        advanceClocks( psToClocks(numPs) ); }

    //---------------------------------------------------------
    // ::nbTransportBw()
    // 
    // Socket callback function (backward path on advanceTargetSocket).
    //---------------------------------------------------------

    virtual tlm::tlm_sync_enum nbTransportBw(
        tlm::tlm_generic_payload &trans, tlm::tlm_phase &phase
        /*, unsigned long long *delay*/ )
    {   errorUnimplementedSocketFunction( "::nbTransportBw()",
            __LINE__, __FILE__ ); return tlm::TLM_COMPLETED; }

  protected:

    //---------------------------------------------------------
    // Error Handlers                           -- johnS 4-1-11
    //---------------------------------------------------------

    static void errorOnTransport(
        const char *functionName, int line, const char *file )
    {   char messageBuffer[1024];
        sprintf( messageBuffer,
            "Error on transport socket '%s' [line #%d of '%s'].\n",
            functionName, line, file );
        RAWC_REPORT_FATAL( "XLVIP-FATAL", messageBuffer ); }

    void errorUnimplementedSocketFunction( const char *functionName,
        int line, const char *file ) const
    {   fprintf( stdout, "XLVIP-FATAL: "
            "Attempted call on unimplemented socket function "
            "'%s' on target socket of class XlTlmTargetConduit "
            "[line #%d of '%s'].\n", functionName, line, file ); }

};

#endif // _XlTlmTimeAdvancer_h_
