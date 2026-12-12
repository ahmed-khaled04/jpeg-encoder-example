#ifndef VSI_CAN_FD_TRANSPORT_ADAPTER_TRAITS_H
#define VSI_CAN_FD_TRANSPORT_ADAPTER_TRAITS_H

template <typename TSession>
struct VsiCanFdTransportAdapterTraits
{
    // Intentionally empty.
    //
    // Each supported session type must provide a specialization.
};

#endif // VSI_CAN_FD_TRANSPORT_ADAPTER_TRAITS_H
