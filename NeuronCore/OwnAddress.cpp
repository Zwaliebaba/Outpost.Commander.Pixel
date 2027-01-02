#include "pch.h"

#include "NeuronCore.h"

#include <winsock2.h>
#include <ws2tcpip.h>

#include "OwnAddress.h"

namespace Neuron
{

  bool IsOwnAddress(const std::string& _address) noexcept
  {
    sockaddr_in place{};
    place.sin_family = AF_INET; // Port 0 is any port that is free.
    WSADATA ignored{};
    if (inet_pton(AF_INET, _address.c_str(), &place.sin_addr) != 1 || WSAStartup(MAKEWORD(2, 2), &ignored) != 0)
    {
      return false;
    }
    // Windows lets nobody use an address that belongs to another computer. Asking it takes less than going through all network cards.
    const SOCKET socket = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    const bool isOwn = socket != INVALID_SOCKET && bind(socket, reinterpret_cast<const sockaddr*>(&place), sizeof(place)) == 0;
    if (socket != INVALID_SOCKET)
    {
      closesocket(socket);
    }
    WSACleanup();
    return isOwn;
  }

} // namespace Neuron
