//============================================================================
// @(#) $Id: VideoStreamConfig.h 1807 2018-06-18 22:57:46Z jstickle $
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


#ifndef _VideoStreamConfig_h
#define _VideoStreamConfig_h

#include "tlm.h"
#include "uvmc_xl_config.h"

namespace XlVip {

//_________________________                                    _______________
// class VideoStreamConfig \__________________________________/ johnS 6-6-2021
//----------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// Title: class VideoStreamConfig: TLM video stream configurator
// ---------------------------------------------------------------------------

// -------------------------------------------------------------
// Topic: Configuring generic video streams passed through TLM fabric
// -------------------------------------------------------------
//
// The ~class VideoStreamConfig~ is designed to support static configurations
// of TLM channels that transport raw video streams between TLM fabric client
// initiator models (such as the PAVE360 CARLA client) and recieving TLM-2.0
// target models
//
// A very good example of a video stream client is the CARLA automotive
// scenario simulator client. The CARLA simulator supports the creation of
// camera sensor objects which can sense visual scene content in the simulated
// scene and pass it to a model as a raw video stream.
//
// Such sensors can be mounted on to any ~actor~ in the simulated sense such as
// on an EGO vehicle whose driving path is being simulated. A camera sensor
// mounted as such would then see the scene that the driver of the EGO vehicle
// would see.
//
// -------------------------------------------------------------
// Topic: VideoStream configuration field definitions
// -------------------------------------------------------------
//
// The following tables show how the initiator of the video stream can inform
// the target of a stream's static parameters such as image size, pixel format,
// etc.
//
// | ------------------------------------
// | Video static configuration options (calls to update_configuration())
// |          NOTE: All of these are part of a "static config (GP ext)" ---+
// |                default value ----------------+                        |
// |          NOTE: Actual # relevant bits shown  |                       /
// |                next to data type -------+    |                      /
// |                                         |    |                     /
// |                                         V    V                    L
// | imageHeight                   uint32_t [32] [1280] # image height
// | imageWidth                    uint32_t [32] [720]  # image width
// | pixelFormat                   uint32_t [32] [V4L2_PIX_FMT_RGBA32]
// | framesPerSec                  uint32_t [32] [10]
//
// NOTE: For pixelFormat definitions please refer to
// ~/usr/include/linux/videodev2.h~ which is the formal pixel format
// specification definitions for the standard open-sourced Linux V4l2 (Video
// for Linux v2) image capture and output facility.
//
// However in this case, rather than depending on the full set of include files
// for V4l2, we just enumerate the subset of those formats that are supported
// in this video stream protocol, namely rawvideo that is either RGBA32 or
// BGRA32. See the enum definition below for how that can be specified.
//
// Static configurations are automatically passed via the generic payload as
// a ~separate dedicated transaction~ from the initiator to transactor IP
// target whenever the conduit automatically detects they have changed on the
// initiator side.
//
// Sideband configurations are things that can change frequently (i.e. with
// each transaction typically). So they are "piggy backed" with each
// TLM GP transaction as an extension.
//
// | ------------------------------------
// | Video sideband configuration items
// |          NOTE: All of these are part of a "sideband config (GP ext)" ---+
// |                default value ----------------+                          |
// |          NOTE: Actual # relevant bits shown  |                         /
// |                next to data type -------+    |                        /
// |                                         |    |                       /
// |                                         V    V                      L
// | ????                          svBit    [1]  [0] # Indicate ???
//
// NOTE: At present there are no sideband configurations passed with video
// streams as they are assumed to be homogenous format representation for each
// successive frame sent in the stream. That means that the static
// configuration defined above is fully sufficient to define how the stream is
// to be interpreted by the TLM-2.0 target model.
//
// -------------------------------------------------------------
// Group: class VideoStreamConfig (SC-side definition)
// -------------------------------------------------------------
//
// Now that we've decided the width of each register field and which
// fields should be included as part of the static configuration vs. the
// sideband configuration, we can define the *class VideoStreamConfig* itself
// as an extension of reusable *class uvmc_xl_config*.
//----------------------------------------------------------------------------

// (begin inline source)

class VideoStreamConfig : public uvmc::uvmc_xl_config {

// (end inline source)

  public:
    // -------------------------------------------------------------
    // Method: ::VideoStreamConfig()
    //
    // And, in the definition of its constructor we can specify the total
    // number of bytes taken up by the static config and that taken up
    // by the sideband config ...

    // (begin inline source)

    VideoStreamConfig()
      : uvmc::uvmc_xl_config(
          ( 32*4 ) / 8,  // staticConfigNumBytes
          ( 0    ) / 8 ) // sidebandConfigNumBytes
    { }
    // (end inline source)

    // See comments about "pixel formats" above.
    enum PIXEL_FORMAT {
        RGBA32,                // RGB Alpha 32 bit pixel format
        BGRA32 };              // BGR Alpha 32 bit pixel format

    //---------------------------------------------------------
    // Accessors

    // -------------------------------------------------------------
    // Method: ::setDefaults()
    //
    // This method can be used to explicitly specify default values for all
    // static and sideband config fields if desired. This was specifically
    // not done in the constructor to allow for situations where a config
    // object is created but has its payload storage is set up externally.
    // In that case we avoid the wasted overhead of setting up default
    // values by not having this operation in the constructor itself.

    // (begin inline source)

    void setDefaults() {
        // Set up default values in this transactor's static configuration.
        // For TLM XRTL transactors, these values are normally queried from
        // the HDL side.
        setImageWidth( 1280 );
        setImageHeight( 720 );
        setPixelFormat( RGBA32 );
        setFramesPerSec( 10 );
    }
    // (end inline source)

    // -------------------------------------------------------------
    // Topic: Video configuration parameter field accessors
    //
    // OK, now our *class VideoStreamConfig* will need special accessors to
    // access the individual fields to ~set~ and ~get~ individual register
    // field values. Each of these accessors can use the underlying
    // ~::set_static_config(), ::get_static_config(), ::set_sideband_config()~,
    // and ~::get_sideband_config()~ accessors of base *class uvmc_xl_config*.
    //
    // The ~::set_*()~ base class accessor functions each take value, 
    // starting bit, and field width values as follows,
    //
    // | void uvmc_xl_config::set_static_config(
    // |     unsigned value, unsigned i, unsigned w );
    // |
    // | void uvmc_xl_config::set_sideband_config(
    // |     unsigned value, unsigned i, unsigned w )
    //
    // The ~::get_*()~ base class accessor functions each take starting bit,
    // and field width and return values as follows,
    //
    // | unsigned uvmc_xl_config::get_static_config(
    // |     unsigned i, unsigned w ) const
    // |
    // | unsigned uvmc_xl_config::get_sideband_config(
    // |     unsigned i, unsigned w ) const
    //
    // NOTE: These are modeled after SV 1800 DPI utility functions,
    // ~svPutPartselBit()~ and ~svGetPartselBit()~. Each value can have a
    // width up to, but not exceeding 32 bits. Larger widths will need
    // to be represented with multiple fields. Doing it this way facilitates
    // dovetailing UVM-Connect TLM fabric with DPI based APIs.
    //
    // OK, here then are the specific accessors for our *class
    // VideoStreamConfig*,
    // -------------------------------------------------------------

    // (begin inline source)

    // Static config 'set' accessors
    void setImageHeight( unsigned imageHeight ) {
        set_static_config( imageHeight, 0, 32 ); }
    void setImageWidth( unsigned imageWidth ) {
        set_static_config( imageWidth, 32, 32 ); }
    void setPixelFormat( unsigned pixelFormat ) {
        set_static_config( pixelFormat, 64, 32 ); }
    void setFramesPerSec( unsigned fps ) {
        set_static_config( fps, 96, 32 ); }

    // Static config 'get' accessors
    unsigned getImageHeight() const {
        return get_static_config( 0, 32 ); }
    unsigned getImageWidth() const {
        return get_static_config( 32, 32 ); }
    unsigned getPixelFormat() const {
        return get_static_config( 64, 32 ); }
    unsigned getFramesPerSec() const {
        return get_static_config( 96, 32 ); }

    // (end inline source)
};
} // namespace XlVip
#endif // _VideoStreamConfig_h
