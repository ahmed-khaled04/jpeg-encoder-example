#ifndef VSI_ETH_SILKIT_TRANSPORT_ADAPTER_TRAITS_H
#define VSI_ETH_SILKIT_TRANSPORT_ADAPTER_TRAITS_H

#include "VsiEthTransportAdapterTraits.h"
#include "VsiEthSilKitTransportAdapter.h"
#include "VsiIpGateway.h"

template <>
struct VsiEthTransportAdapterTraits<VsiSilKitSession*>
{
    using TransportType = VsiEthSilKitTransportAdapter;

    static VsiEthTransportAdapter* create(VsiSilKitSession* session,
                                          const char* controllerName,
                                          const char* networkName,
                                          bool)
    {
        return new VsiEthSilKitTransportAdapter(session, controllerName, networkName);
    }

    static VsiIpGateway* createIpGateway(VsiEthTransportAdapter* transportAdapter,
                                         unsigned char macAddress[],
                                         unsigned char ipAddress[])
    {
        return new VsiIpGateway(transportAdapter, macAddress, ipAddress);
    }
};

#endif // VSI_ETH_SILKIT_TRANSPORT_ADAPTER_TRAITS_H
