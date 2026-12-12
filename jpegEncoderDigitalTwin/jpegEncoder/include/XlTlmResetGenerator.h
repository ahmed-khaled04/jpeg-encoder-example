//============================================================================
// @(#) $Id: XlTlmResetGenerator.h 2013 2022-05-08 06:17:20Z jstickle $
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
    
#ifndef _XlTlmResetGenerator_h_
#define _XlTlmResetGenerator_h_

#include <string>
#include "svdpi.h"
#include "XlTlmConduitPkg.h"

using std::string;

//___________________________                                _________________
// class XlTlmResetGenerator \______________________________/ johnS 10-12-2012
//----------------------------------------------------------------------------

class XlTlmResetGenerator {

  private:
    XlTlm::XlTlmTargetConduit<XlTlmResetGenerator> resetTargetSocket;

  protected:

    // Reusable generic payload transaction.
    tlm::tlm_generic_payload dTrans;

  private:
    unsigned long long dDummyData;

  public:
    //---------------------------------------------------------
    // Constructors/Destructors

    XlTlmResetGenerator();
    virtual ~XlTlmResetGenerator();

    virtual void connect( const char *hdlXactorPath );

    virtual void waitForReset();
    void restart();

    //---------------------------------------------------------
    // nbTransportBw()
    // 
    // Socket callback functions (backward path on resetTargetSocket.
    //---------------------------------------------------------

    // Backward path on resetTargetSocket is not used.
    tlm::tlm_sync_enum nbTransportBw(
        tlm::tlm_generic_payload &trans, tlm::tlm_phase &phase
        /*, unsigned long long *delay*/ )
    {   errorUnimplementedSocketFunction( "::nbTransportBw()",
            __LINE__, __FILE__ ); return tlm::TLM_COMPLETED; }

    //---------------------------------------------------------
    // Error Handlers                           -- johnS 4-1-11
    //---------------------------------------------------------

    void errorUnimplementedSocketFunction( const char *functionName,
        int line, const char *file ) const
    {   fprintf( stdout, "XLVIP-FATAL: "
            "Attempted call on unimplemented socket function "
            "'%s' on target socket of class XlTlmTargetConduit "
            "[line #%d of '%s'].\n", functionName, line, file ); }
};

#endif // _XlTlmResetGenerator_h_
