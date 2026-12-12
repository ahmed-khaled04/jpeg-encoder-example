//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2021 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiEthGatewayApi_h
#define _VsiEthGatewayApi_h

#include <sys/types.h>
#include <sys/socket.h>

//________________________                                     _______________
// class VsiEthGatewayApi \___________________________________/ johnS 11-25-24
//----------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// Title: namespace VsiEthGatewayApi: POSIX network socket programming API facade
// ---------------------------------------------------------------------------
// 
// The ~namepace VsiEthGatewayApi~ is facade of standalone functions that
// impersonate a traditional POSIX network socket programming API.
//
// This entire class is nothing but a set of standalone functions that mirror
// much what is documented in the standard POSIX network programming API (see
// the header file, ~/usr/include/sys/socket.h~). The intent is that an
// application can be created that will interface to the ethernet protocol
// interfaces of the TLM fabric using PAVE's *VsiEthGateway* devices and that
// programming such an app is a very simple modification from how it would be
// programmed using the POSIX API functions themselves. The difference being
// that the POSIX functions will actually interact with the host machine's
// software stack (Linux drivers, ethernet controller devices, etc) whereas
// these functions will instead divert the calls to the VSI TLM fabric
// infrastructure for handling of ethernet socket connections and
// communications.
//
// At present this particular implementation only has support for UDP sockets
// (*sock_type=SOCK_DGRAM*) but could conceivably extended for other socket
// types primarily TCP (*sock_type=SOCK_STREAM*). So most of this document will
// be focused on UDP socket support for the time being.
//
// ---------------------------------------------------------------------------
// Topic: API is built over class VsiEthGateway interface
//
// The underlying "ethernet device" interfaces are actually implemented as
// virtual ethernet device controllers called *class VsiEthGateway* objects
// which are well established PAVE360 low level ethernet protocol interfaces to
// the TLM fabric.
//
// See the <class VsiEthGateway: Ethernet gateway network interface device>
// section of this document for more details about this class.
//
// So each VsiEthGateway can be thought of as a network controller device that
// interfaces with a pair of TLM conduits for each of the TX and RX
// directional traffic streams. These conduits are capable of carrying any type
// of ethernet frame packet in that is colored into the ~TLM generic payloads~
// (TLM GP's) that can be carried over the conduits.
//
// ---------------------------------------------------------------------------
// Topic: VsiEthGatewayApi general use model
//
// The *namespace VsiEthGatewayApi* provides a loose mapping between traditional
// POSIX socket FD's (file descriptors) and the underlying ethernet device. In
// real computers this mapping is typically managed with route tables but this
// API facade really has nothing quite that sophisticated - yet.
//
// As such the device interfaces are constructed apriori before any of the
// socket API calls can be used. This is done with the non-standard
// *registerEthDevice()* function in the API. Each call to
// *registerEthDevice()* adds a new VsiEthGateway instance to the ~device
// table~. Once this non-standard call is used to set up the available devices
// all subsequent function calls are straight from the set of POSIX compliant
// socket API functions and sockets are created and accessed in a way that is
// very well documented for the POSIX API.
//
// Each VsiEthGateway is given a fixed assignment to both its ~MAC hardware
// address~ (*myMacAddress*) and its ~IPv4 address~ (*myIpAddress*). You can
// think of this as similar in function to assignment of an ETH device IP
// address on a real computer using the traditional Linux *ifconfig* or
// ~iproute2~ *ip* command line utilities.
//
// So each VsiEthGateway is created apriori and assigned the above 2 address
// types.
//
// Standard usage for UDP or TCP connections for both client-side and
// server-side peers is to first call the *socket()* function to create a ~file
// descriptor (FD)~.
//
// For clients, the *socket()* call can be followed by a *connect()* call. For
// TCP connections this establishes a dedicated reliable connection that is
// bound to the TCP peer server-side and persists until the socket is closed.
// To quote ~Beej's Guide to Network Programming~ (highly recommended - see 
// https://beej.us/guide/bgnet/pdf/bgnet_usl_c_1.pdf),
//
// - ~Stream [TCP] sockets are reliable two-way connected communication
//    streams. If you output two items into the socket in the order '1, 2',
//    they will arrive in the order '1, 2' at the opposite end. They will also
//    be error-free. I'm so certain, in fact, they will be error-free, that I'm
//    just going to put my fingers in my ears and chant 'la la la la' if anyone
//    tries to claim otherwise.~ :-)
//
// Unlike TCP connections, for UDP connections there is no reliable persistent
// ~stateful~ connection between client and server peers - hence the acronym
// ~Unreliable Datagram Protocol (UDP)~. This is because UDP connections are
// effectively _connectionless_ and non-stateful. So in this case the
// *connect()* function has limited meaning. Really it just establishes the
// default destination IP information for subsequent calls to *send()*.
//
// UDP clients then use the *connect()* call to create a quasi mapping between
// the socket's file descriptor and an ETH device interface based on what the
// intended destination IP it is to be routed through. Again, normally this is
// done with routing tables but in this case there is limited support for
// routing when just single device interfaces (i.e. VsiEthGateway's) are used.
//
// Note that clients can also pass destination IP's via *sendto()* variations
// of the send calls. When just *send()* is used, the destination IP is assumed
// to be that passed into the last *connect()* call.
//
// For server-side, the *socket()* call is followed with a call to *bind()*
// typically for both TCP and UDP. The *bind()* call simply maps a local IP
// address to a selected server-side ethernet device. This IP address argument
// to the *bind()* function can be either a specific ipv4 or ipv6 (typically
// ipv4) address or it can be the special code *INADDR_ANY*. In this case the
// bind() will have the effect of defaulting to the *myIpAddress* already
// assigned when the underlying VsiEthGateway device was created.
//
// Once client and servers have established ETH sockets and bound their IP
// addresses, UDP datagram communication can proceed. The primary functions
// to send datagrams are *send()* and *sendto()*. The only difference between
// these is that *sendto()* can override the destination IP address whereas
// *send()* just defaults to that established with the *connect()* call.
//
// And the primary functions to receive datagrams are *recv()* and
// *recvfrom()*. The difference between *recv()* and *recvfrom()* is that
// *recv()* just delivers the packet without saying where it came from whereas
// *recvfrom()* indicates the IP address of the source of the packet.
//
// Details of the API functions are not given here as these are well documented
// in the man pages associated with each function. You will see the supported
// functions in ~VsiEthGatewayApi.h~ under ~$PAVE_HOME/include~.
//----------------------------------------------------------------------------

namespace VsiEthGatewayApi {
#ifndef VSI_SYSTEM_C_CLIENT
    // Set up TLM fabric session.
    void setSession( void *rawcTlmSessionHandle );
#endif
    // Register externally generated VsiEthGateway. This gets added to a list
    // of externally created VsiEthGateway devices for use in interfacing.
    void registerEthDevice( void *ethGateway );

    //------------------------------------------------------------
    // POSIX UDP socket API compatible methods
    //   See /usr/include/sys/socket.h for original definitions.

    // socket()
    //   Create a new socket of type TYPE in domain DOMAIN, using protocol
    //   PROTOCOL.  If PROTOCOL is zero, one is chosen automatically. Returns a
    //   file descriptor for the new socket, or -1 for errors.
    int socket( int __domain, int __type, int __protocol );

    // client connect() function
    // connect()
    //
    // Open a connection on socket FD to peer at ADDR (which LEN bytes long).
    // For connectionless socket types, just set the default address to send to
    // and the only address from which to accept transmissions.
    int connect (int __fd, const struct sockaddr *__addr,
        socklen_t __len);

    // server bind() function
    // bind()
    //   Give the socket FD the local address ADDR (which is LEN bytes long).
    //   NOTE: Use this on server-side connections only, to bind to socket fd.
    int bind ( int __fd, const struct sockaddr *__addr,
        socklen_t __len );

    // send()
    //   Send N bytes of BUF to socket FD. Returns the number sent or -1.
    ssize_t send( int __fd, const void *__buf, size_t __n, int __flags );

    // recv()
    // Read N bytes into BUF from socket FD. Returns the number read or -1 for
    // errors.
    ssize_t recv( int __fd, void *__buf, size_t __n, int __flags);

    // sendto()
    //   Send N bytes of BUF on socket FD to peer at address ADDR (which is
    //   ADDR_LEN bytes long).  Returns the number sent, or -1 for errors.
    ssize_t sendto(
        int __fd, const void *__buf, size_t __n,
        int __flags, const struct sockaddr *__addr, socklen_t __addr_len );

    // recvfrom()
    //   Read N bytes into BUF through socket FD.
    //   If ADDR is not NULL, fill in *ADDR_LEN bytes of it with tha address of
    //   the sender, and store the actual size of the address in *ADDR_LEN.
    //   Returns the number of bytes read or -1 for errors.
    ssize_t recvfrom(
        int __fd, void *__restrict __buf, size_t __n,
        int __flags, struct sockaddr *__addr, socklen_t *__addr_len );

    // close()
    //   Close the file descriptor FD.
    int close( int __fd );
};
#endif // _VsiEthGatewayApi_h
