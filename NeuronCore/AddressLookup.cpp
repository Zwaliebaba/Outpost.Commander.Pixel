#include "pch.h"

#include "NeuronCore.h"

#include <winsock2.h>
#include <ws2tcpip.h>

#include "AddressLookup.h"

#include <array>
#include <mutex>
#include <thread>
#include <utility>

namespace Neuron
{

  std::vector<std::string> AddressesOf(const std::string& _name)
  {
    std::vector<std::string> addresses;
    WSADATA ignored{};
    if (WSAStartup(MAKEWORD(2, 2), &ignored) != 0)
    {
      return addresses;
    }
    addrinfo wanted{};
    wanted.ai_family = AF_INET;
    wanted.ai_socktype = SOCK_DGRAM;
    addrinfo* found = nullptr;
    // Windows would take no name at all for this computer.
    if (!_name.empty() && getaddrinfo(_name.c_str(), nullptr, &wanted, &found) == 0)
    {
      for (const addrinfo* entry = found; entry != nullptr; entry = entry->ai_next)
      {
        std::array<char, INET_ADDRSTRLEN> text{};
        const auto* place = reinterpret_cast<const sockaddr_in*>(entry->ai_addr);
        if (inet_ntop(AF_INET, &place->sin_addr, text.data(), text.size()) != nullptr)
        {
          addresses.emplace_back(text.data());
        }
      }
      freeaddrinfo(found);
    }
    WSACleanup();
    return addresses;
  }

  struct AddressLookup::State
  {
    std::mutex mutex;
    std::optional<std::vector<std::string>> found;
  };

  AddressLookup::AddressLookup(std::string _name)
    : m_state(std::make_shared<State>())
  {
    std::thread(
      [state = m_state, name = std::move(_name)]
      {
        std::vector<std::string> found = AddressesOf(name);
        const std::scoped_lock lock(state->mutex);
        state->found = std::move(found);
      })
      .detach();
  }

  std::optional<std::vector<std::string>> AddressLookup::Found() const
  {
    const std::scoped_lock lock(m_state->mutex);
    return m_state->found;
  }

} // namespace Neuron
