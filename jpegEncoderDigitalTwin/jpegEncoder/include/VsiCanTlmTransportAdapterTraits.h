#ifndef VSI_CAN_TLM_TRANSPORT_ADAPTER_TRAITS_H
#define VSI_CAN_TLM_TRANSPORT_ADAPTER_TRAITS_H

#include "VsiCanTransportAdapterTraits.h"
#include "VsiCanTlmTransportAdapter.h"

template <>
struct VsiCanTransportAdapterTraits <RawcTlmApi::RawcTlmApiThreaded>
{
    using TransportType = VsiCanTlmTransportAdapter;
    static VsiCanTransportAdapter* create(RawcTlmApi::RawcTlmApiThreaded* session, const char* txConduitId, const char* rxConduitId)
    {
        return new VsiCanTlmTransportAdapter(session, txConduitId, rxConduitId);
    }
};

#endif // VSI_CAN_TLM_TRANSPORT_ADAPTER_TRAITS_H
