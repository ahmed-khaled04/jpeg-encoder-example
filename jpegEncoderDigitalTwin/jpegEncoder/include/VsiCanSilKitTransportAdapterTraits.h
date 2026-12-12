#ifndef VSI_CAN_SILKIT_TRANSPORT_ADAPTER_TRAITS_H
#define VSI_CAN_SILKIT_TRANSPORT_ADAPTER_TRAITS_H

#include "VsiCanTransportAdapterTraits.h"
#include "VsiCanSilKitTransportAdapter.h"

template <>
struct VsiCanTransportAdapterTraits <VsiSilKitSession>
{
    using TransportType = VsiCanSilKitTransportAdapter;
    static VsiCanTransportAdapter* create(VsiSilKitSession* session, const char* txConduitId, const char* rxConduitId)
    {
        return new VsiCanSilKitTransportAdapter(session, txConduitId, rxConduitId);
    }
};

#endif // VSI_CAN_SILKIT_TRANSPORT_ADAPTER_TRAITS_H
