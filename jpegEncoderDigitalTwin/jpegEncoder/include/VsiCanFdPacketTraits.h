#ifndef VSI_CAN_FD_PACKET_TRAITS_H
#define VSI_CAN_FD_PACKET_TRAITS_H

#include <cstddef>
#include <cstdint>

template <typename TPacket>
struct VsiCanFdPacketTraits
{
    // Intentionally empty.
    //
    // Each supported native packet type must provide a specialization.
};

#endif // VSI_CAN_FD_PACKET_TRAITS_H