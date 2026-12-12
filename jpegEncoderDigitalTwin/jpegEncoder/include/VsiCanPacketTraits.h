#ifndef VSI_CAN_PACKET_TRAITS_H
#define VSI_CAN_PACKET_TRAITS_H

template <typename TPacket>
struct VsiCanPacketTraits 
{
    // Intentionally empty.
    //
    // Each supported native packet type must provide
    // a specialization. 
};

#endif // VSI_CAN_PACKET_TRAITS_H
