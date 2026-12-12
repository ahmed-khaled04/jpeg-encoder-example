//============================================================================
// @(#) $Id: XlBitVecCaster.h 1972 2021-05-20 10:17:03Z markma $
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

#ifndef _XlBitVecCaster_h
#define _XlBitVecCaster_h

#include "svdpi.h"

namespace XlVip {

//______________________                                     _________________
// class XlBitVecCaster \___________________________________/ johnS 10-23-2008
//
// It eases the conversion from/to svBitVecVal representation to/from
// the C/C++ primitive 64 bit data types.
//
// This class has appropriate casting and assignment operators that
// automatically know how to convert to/from svBitVecVal * <-> bit [63:0]
// representations from/to either void * opaque C pointer or an
// unsigned long long.
//
// This class is useful for passing opaque C pointers to be stored anonymously
// the HDL side of a design for later retreival via a DPI function.
//---------------------------------------------------------------------------

class XlBitVecCaster {
  private: 
    union {
        svBitVecVal bitVecRep[2];
        unsigned long long cRep; 
        void *cHandle; 
    } dValueHolder;

  public:

    XlBitVecCaster &operator = ( const svBitVecVal *bitVecRep ){
        dValueHolder.bitVecRep[0] = bitVecRep[0];
        dValueHolder.bitVecRep[1] = bitVecRep[1];
        return *this;
    }

    XlBitVecCaster &operator = ( const int *bitVecRep ){
        dValueHolder.bitVecRep[0] = bitVecRep[0];
        dValueHolder.bitVecRep[1] = bitVecRep[1];
        return *this;
    }

    XlBitVecCaster &operator = ( unsigned long long cRep ){
        dValueHolder.cRep = cRep;
        return *this;
    }

    XlBitVecCaster &operator = ( void *cHandle ){
        dValueHolder.cHandle = cHandle;
        return *this;
    }

    svBitVecVal &operator[] ( int index ){
        return dValueHolder.bitVecRep[index];
    }

    const svBitVecVal &operator[] ( int index ) const {
        return dValueHolder.bitVecRep[index];
    }

    operator       svBitVecVal * ()       { return dValueHolder.bitVecRep; }
    operator const svBitVecVal * () const { return dValueHolder.bitVecRep; }

    operator unsigned long long () { return dValueHolder.cRep; }

    operator void * () { return dValueHolder.cHandle; }

    XlBitVecCaster(){ *this = (unsigned long long)0; }
    XlBitVecCaster( const svBitVecVal *bitVecRep ){ *this = bitVecRep; }
    XlBitVecCaster( const int *bitVecRep ){ *this = bitVecRep; }
    XlBitVecCaster( unsigned long long cRep ){ *this = cRep; }
    XlBitVecCaster( void *cHandle ){ *this = cHandle; }
};

};

#endif // _XlBitVecCaster_h
