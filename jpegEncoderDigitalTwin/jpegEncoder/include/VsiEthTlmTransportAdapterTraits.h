#ifndef VSI_ETH_TLM_TRANSPORT_ADAPTER_TRAITS_H
#define VSI_ETH_TLM_TRANSPORT_ADAPTER_TRAITS_H

#include "VsiEthTransportAdapterTraits.h"
#include "VsiEthTlmTransportAdapter.h"
#include "VsiIpGateway.h"

#ifndef VSI_SYSTEM_C_CLIENT
template <>
struct VsiEthTransportAdapterTraits<RawcTlmApi::RawcTlmApiThreaded*>
{
    using TransportType = VsiEthTlmTransportAdapter;

    static VsiEthTransportAdapter* create(RawcTlmApi::RawcTlmApiThreaded* session, const char* txConduitId, const char* rxConduitId, bool isIpGateway)
    {
        return new VsiEthTlmTransportAdapter(session, txConduitId, rxConduitId, isIpGateway);
    }

    static VsiIpGateway* createIpGateway(VsiEthTransportAdapter* transportAdapter,
                                         unsigned char macAddress[],
                                         unsigned char ipAddress[])
    {
        return new VsiIpGateway(transportAdapter, macAddress, ipAddress);
    }
};
#else
template <>
struct VsiEthTransportAdapterTraits<sc_module_name>
{
    using TransportType = VsiEthTlmTransportAdapter;

    static VsiEthTransportAdapter* create(sc_module_name name, const char* txConduitId, const char* rxConduitId, bool isIpGateway)
    {
        return new VsiEthTlmTransportAdapter(name, txConduitId, rxConduitId, isIpGateway);
    }

    static VsiIpGateway* createIpGateway(VsiEthTransportAdapter* transportAdapter,
                                         unsigned char macAddress[],
                                         unsigned char ipAddress[])
    {
        return new VsiIpGateway("VsiIpGateway", transportAdapter, macAddress, ipAddress);
    }
};

template <>
struct VsiEthTransportAdapterTraits<const char*>
{
    using TransportType = VsiEthTlmTransportAdapter;

    static VsiEthTransportAdapter* create(const char* name, const char* txConduitId, const char* rxConduitId, bool isIpGateway)
    {
        return new VsiEthTlmTransportAdapter(sc_module_name(name), txConduitId, rxConduitId, isIpGateway);
    }

    static VsiIpGateway* createIpGateway(VsiEthTransportAdapter* transportAdapter,
                                         unsigned char macAddress[],
                                         unsigned char ipAddress[])
    {
        return new VsiIpGateway("VsiIpGateway", transportAdapter, macAddress, ipAddress);
    }
};
#endif

#endif // VSI_ETH_TLM_TRANSPORT_ADAPTER_TRAITS_H
