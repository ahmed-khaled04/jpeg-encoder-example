#ifndef VSI_CAN_FD_SILKIT_TRANSPORT_ADAPTER_TRAITS_H
#define VSI_CAN_FD_SILKIT_TRANSPORT_ADAPTER_TRAITS_H

#include "VsiCanFdSilkitTransportAdapter.h"
#include "VsiCanFdTransportAdapterTraits.h"

template <>
struct VsiCanFdTransportAdapterTraits<VsiSilKitSession>
{
    using TransportType = VsiCanFdSilkitTransportAdapter;
    static VsiCanFdTransportAdapter* create(VsiSilKitSession* session, const char* txConduitId, const char* rxConduitId)
    {
        return new VsiCanFdSilkitTransportAdapter(session, txConduitId, rxConduitId);
    }
};

#endif // VSI_CAN_FD_SILKIT_TRANSPORT_ADAPTER_TRAITS_H
