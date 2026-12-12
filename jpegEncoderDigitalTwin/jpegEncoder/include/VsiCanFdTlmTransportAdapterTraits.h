#ifndef VSI_CAN_FD_TLM_TRANSPORT_ADAPTER_TRAITS_H
#define VSI_CAN_FD_TLM_TRANSPORT_ADAPTER_TRAITS_H

#include "VsiCanFdTlmTransportAdapter.h"
#include "VsiCanFdTransportAdapterTraits.h"

template <>
struct VsiCanFdTransportAdapterTraits<RawcTlmApi::RawcTlmApiThreaded>
{
    using TransportType = VsiCanFdTlmTransportAdapter;

    static VsiCanFdTransportAdapter* create(
        RawcTlmApi::RawcTlmApiThreaded* session,
        const char* txConduitId,
        const char* rxConduitId)
    {
        return new VsiCanFdTlmTransportAdapter(session, txConduitId, rxConduitId);
    }
};

#endif // VSI_CAN_FD_TLM_TRANSPORT_ADAPTER_TRAITS_H
