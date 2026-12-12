/*
 * QEMU System Emulator - TAP API extension
 *
 * Copyright (c) 2003-2008 Fabrice Bellard
 * Copyright (c) 2009 Red Hat, Inc.
 * Copyright (c) 2016 John Stickley, Mentor Graphics
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL
 * THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 * THE SOFTWARE.
 */

#ifndef _VsiTapApi_h
#define _VsiTapApi_h

#include "VsiCommon.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*VsiTapApiPacketHandler)(
    void *apiHandle, int tapFd,
    unsigned payloadNumBytes, unsigned char *payloadBuf,
    unsigned char *metaData, void *context );

//________                                                    ________________
// VsiTapApi \__________________________________________________/ johnS 8-21-2015
//
// Simplified C API to QEMU net/tap.c network TAP device interface. This
// facility incorporates elements of the QEMU TAP API verbatim but envelopes
// it with a more abstract and simplified API that is also equipped to process
// auxiliary ~meta-data~ that can be associated with conventional network
// packets.
//
// This API is designed to conveniently support both a ~single-thread~ use
// model for which a single thread can service simultaneous traffic on
// mulitple TAP ports.
//
// Or it can support a more advanced ~thread-per-port (TPP)~ use model in
// which a dedicated pthread (or any other type of threading facility) can
// can be forked to service each TAP port.
//
// NOTE: Thread safety mechanisms *are not* builtin to this API. It is
// the responsibility of the application to do proper resource locking for
// contended accesses to this API using the mechanisms provided for this
// purpose by whatever threading system (such as ~pthreads~) is being used.
//----------------------------------------------------------------------------

//---------------------------------------------------------
// VsiTapApiInit()                             johnS 8-21-2015
// VsiTapApiDestroy()
// VsiTapApiManagerNumBytes()
//
// Initialize VsiTapApi facility and obtain handle to be passed to all subsequent
// API calls.
//
// If ~tapApiManagerStorage~ is NULL, the API manager object is allocated
// internally to the ~VsiTapApiInit()~ call.
//
// However, an application can pre-allocate storage for this object and
// optionally pass a pointer to that storage into the ~VsiTapApiInit()~ call.
// This allows for the possibilty of keeping the entire VsiTapApiManager, and
// hence all of its internal reusable packet buffers co-located in a shared
// memory area that may optionally be shared with another process to absolutely
// minimuze the amount of memory-to-memory copy (~memcpy()~) operations
// required.
//
// In this case the ~VsiTapApiManagerNumBytes()~ accessor can be called by the
// application to know apriori how much storage to allocate before calling
// ~VsiTapApiInit()~.
//
// NOTE: This should be done only once before any TAP service threads are
// invoked in a TPP use model.
//---------------------------------------------------------

void *VsiTapApiInit( void *tapApiManagerStorage );
void VsiTapApiDestroy( void *apiHandle, void *tapApiManagerStorage );
unsigned VsiTapApiManagerGetNumBytes();

//---------------------------------------------------------
// VsiTapApiLinkUp()                           johnS 8-21-2015
//
// This function will bring the link up for the specified TAP connection
// between the VsiTapApi server and its client. It blocks the calling thread
// until of the VHOST operations to configure and negotiate the link
// between the given TAP have been performed.
//---------------------------------------------------------

void VsiTapApiLinkUp( void *apiHandle, int tapFd );

//---------------------------------------------------------
// VsiTapApiRegisterPacketHandler()            johnS 8-21-2015
//
// Register a VsiTapApiPacketHandler callback function for this particular TAP fd.
//
// The TAP API dispatcher (invoked in the ~VsiTapApiPoll()~ function) will
// call this handler for each packet received on that particular TAP fd.
//
// This allows for distinct callback handlers to be registered for each opened
// TAP device.
//
// Callbacks for a given TAP fd can be changed at any time by simply calling
// this function again.
//---------------------------------------------------------

void VsiTapApiRegisterPacketHandler(
    void *apiHandle, int tapFd,
    VsiTapApiPacketHandler packetHandler, void *context );

//---------------------------------------------------------
// VsiTapApiOpen()                             johnS 8-21-2015
// VsiTapApiClose()
//
// Simplified API facade functions to QEMU's ~net_tap_init()~, ~tap_cleanup()~
// functions to open and close linux TAP I/O devices (a.k.a. /dev/net/tun
// devices).
//
// The ~tapIfName~ parameter is the name of the TAP device (such as tap10,
// tap20, vnatap10, vnatap20, etc.).
//
// Notice that ~VsiTapApiOpen()~ can also be passed names of launch scripts
// that are run prior to opening or after closing a TAP fd. If these feature
// is not used, simply pass strings with value "no" as these names (consistent
// with QEMU semantics).
//
// The ~isBlocking~ parameter indicates whether read or write ops on
// the tap should be blocking or non-blocking.
//
// The ~VsiTapApiOpen()~ will return a TAP fd representing the Linux device handle
// of the opened TAP device. A -1 indicates an error.
//---------------------------------------------------------

int VsiTapApiOpen(
    void *apiHandle,
    const char *tapIfName,
    const char *setupScript,
    const char *setdownScript,
    int isBlocking );

void VsiTapApiClose( void *apiHandle, int tapFd );

//---------------------------------------------------------
// VsiTapApiRead()                             johnS 8-21-2015
//
// This is function to blockingly read a TAP port into a buffer associated
// with the specified TAP fd. This function should only be used with a
// ~thread-per-port (TPP) use model described at the begining of this section.
//
// The function is given the VsiTapApi session handle, the TAP fd, a pointer
// and max size of a payload read buffer, and a meta-data array storage pointer.
//
// It returns the number of payload bytes read and fills out the meta-data
// array and payload buffer appropriately with the contents of the received
// packet.
//
// Note: Both ~payloadBuf~ and ~metaDataArray~ can be NULL. If ~payloadBuf~ is
// NULL the function will read into the builtin buffer that is associated
// with the given TAP fd. The ~VsiTapApiGetPayloadBuf()~ accessor can be used
// to return a pointer to that buffer. if ~metaDataArray~ is NULL, it simply
// won't be filled out with meta-data info associated with the packet.
//
// Note: If using a single-thread program where all open TAP fd's are managed
// via the ~select()~ function please use the ~VsiTapApiPoll()~ function with the
// callback mechanism defined below. This function ~TapiApiRead()~ should only
// be used when using a ~thread-per-port (TPP)~ usage model where a dedicated
// thread is used to service each TAP port.
//---------------------------------------------------------

int VsiTapApiRead( void *apiHandle, int tapFd,
    unsigned payloadBufMaxBytes, unsigned char *payloadBuf,
	unsigned char *metaDataArray );

//---------------------------------------------------------
// VsiTapApiWrite()                            johnS 8-21-2015
//
// This is a function to blockingly write an etherFrame packet buffer
// associated with the specified TAP fd out to the TAP device.
//
// The function is given the VsiTapApi session handle, the TAP fd, a pointer
// to the etherFrame payload buffer, the number of bytes in the payload buffer
// to be sent, and a meta-data array content pointer.
//
// Note: Both ~payloadBuf~ and ~metaDataArray~ can be NULL. If ~payloadBuf~
// is NULL the function will send the builtin buffer that is associated with
// the given TAP fd (which may have already been filled out on a prior read
// call, or used the accessor ~VsiTapApiGetPayloadBuf()~ to get a buffer
// to fill out).
//
// The ~VsiTapApiGetPayloadBuf()~ accessor will return a pointer to the
// builtin buffer associated with the TAP fd that can be used for write
// operations.
//---------------------------------------------------------

void VsiTapApiWrite( void *apiHandle, int tapFd,
    unsigned payloadNumBytes, const unsigned char *payloadBuf,
    const unsigned char *metaDataArray );

//---------------------------------------------------------
// VsiTapApiPoll()                             johnS 8-21-2015
//
// This is a polling function that calls the system function, ~select()~ to
// service relevant open TAP fd's. This function can conveniently be used in
// a ~single-thread~ use model for which a single thread can service
// simultaneous traffic on mulitple ports.
//
// Poll will go into an infinite loop that will only be exited on an error
// condition, a SIGHUP signal, or typing 'q<ret>' to the console.
//
// As packets are received from the TAP device, they will be dispatched via
// the registered VsiTapApiPacketHandler callback function for the particular
// TAP fd on which it was registered.
//---------------------------------------------------------

void VsiTapApiPoll( void *apiHandle );

//---------------------------------------------------------
// VsiTapApiVsockPoll()                         johnS 7-7-2016
//
// Poll for VHOST ops on a vhost-user backend Unix Domain Socket (UDS)
// 'vsock' interface.
//---------------------------------------------------------

void VsiTapApiVsockPoll( void *apiHandle );

//---------------------------------------------------------
// Accessors                                johnS 8-21-2015
//
// VsiTapApiGetPayloadTxBuf()
// VsiTapApiGetPayloadRxBuf()
// VsiTapApiGetRawTxBuf()
// VsiTapApiGetRawRxBuf()
// VsiTapApiGetRawBufLen()
// VsiTapApiFd2Name()
//
// Given a TAP descriptor, the first accessor returns a pointer to the
// etherFrame payload portion of the builtin raw buffer for that descriptor.
// The payload portion may or may not follow a virtio_net_header (a.k.a.
// vnet_hdr) depending on whether one is used or not. This is general a detail
// hidden from the application which will only deal with etherFrame payloads
// starting with MAC addresses (no preamble at this level since layer 2+).
//
// However, if there is a reason (such as for debug purposes) for the
// application to want to access the raw buffer which includes both the
// vnet_hdr and the payload, the second accessor below, VsiTapApiGetRawBuf() can
// be used for that purpose.
//
// The third accessor gives a the raw buffer length given a payload length.
// In some cases the two may be the same if vnet_hdr's are not being used
// internally. But this function has the knowledge of whether they are being
// used with a given TAP fd and so can provide this information.
//
// the VsiTapApiFd2Name() access converts an fd number to the socket name.
//---------------------------------------------------------

unsigned char *VsiTapApiGetPayloadTxBuf( void *apiHandle, int tapFd );
unsigned char *VsiTapApiGetPayloadRxBuf( void *apiHandle, int tapFd );

unsigned char *VsiTapApiGetRawTxBuf( void *apiHandle, int tapFd );
unsigned char *VsiTapApiGetRawRxBuf( void *apiHandle, int tapFd );

unsigned VsiTapApiGetRawBufLen(
    void *apiHandle, int tapFd, unsigned payloadNumBytes );

const char *VsiTapApiFd2Name( void *apiHandle, int tapFd );

#ifdef __cplusplus
}
#endif

#endif // _VsiTapApi_h
