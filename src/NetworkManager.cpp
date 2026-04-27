#include "NetworkManager.h"

#include <utility>
#include <vector>

#if __has_include(<enet/enet.h>)
#include <enet/enet.h>
#define BREAKOUT_HAS_ENET 1
#else
#define BREAKOUT_HAS_ENET 0
#endif

struct NetworkManager::Impl {
    NetworkRole role = NetworkRole::Offline;
    std::string statusText = "NET Offline";

#if BREAKOUT_HAS_ENET
    ENetHost* host = nullptr;
    ENetPeer* peer = nullptr;
    bool enetReady = false;
    bool connected = false;

    bool EnsureEnet() {
        if (enetReady) {
            return true;
        }
        if (enet_initialize() != 0) {
            statusText = "NET enet_initialize failed";
            return false;
        }
        enetReady = true;
        return true;
    }

    void DestroyHost() {
        if (peer) {
            enet_peer_disconnect(peer, 0);
            peer = nullptr;
        }
        if (host) {
            enet_host_destroy(host);
            host = nullptr;
        }
        connected = false;
    }
#endif
};

NetworkManager::NetworkManager()
    : impl(std::make_unique<Impl>()) {
}

NetworkManager::~NetworkManager() {
#if BREAKOUT_HAS_ENET
    if (impl->host) {
        impl->DestroyHost();
    }
    if (impl->enetReady) {
        enet_deinitialize();
        impl->enetReady = false;
    }
#endif
}

bool NetworkManager::StartHost(uint16_t port) {
    impl->role = NetworkRole::Host;

#if BREAKOUT_HAS_ENET
    if (!impl->EnsureEnet()) {
        return false;
    }

    ENetAddress address{};
    address.host = ENET_HOST_ANY;
    address.port = port;

    impl->host = enet_host_create(&address, 1, 2, 0, 0);
    if (!impl->host) {
        impl->statusText = "NET host create failed";
        return false;
    }

    impl->statusText = "NET Host waiting";
    return true;
#else
    (void)port;
    impl->statusText = "NET ENet headers missing";
    return false;
#endif
}

bool NetworkManager::StartClient(const std::string& hostName, uint16_t port) {
    impl->role = NetworkRole::Client;

#if BREAKOUT_HAS_ENET
    if (!impl->EnsureEnet()) {
        return false;
    }

    impl->host = enet_host_create(nullptr, 1, 2, 0, 0);
    if (!impl->host) {
        impl->statusText = "NET client create failed";
        return false;
    }

    ENetAddress address{};
    address.port = port;
    if (enet_address_set_host(&address, hostName.c_str()) != 0) {
        impl->statusText = "NET bad host";
        return false;
    }

    impl->peer = enet_host_connect(impl->host, &address, 2, 0);
    if (!impl->peer) {
        impl->statusText = "NET connect failed";
        return false;
    }

    impl->statusText = "NET Client connecting";
    return true;
#else
    (void)hostName;
    (void)port;
    impl->statusText = "NET ENet headers missing";
    return false;
#endif
}

void NetworkManager::Service(std::vector<NetworkEvent>& events) {
    events.clear();

#if BREAKOUT_HAS_ENET
    if (!impl->host) {
        return;
    }

    ENetEvent event{};
    while (enet_host_service(impl->host, &event, 0) > 0) {
        switch (event.type) {
            case ENET_EVENT_TYPE_CONNECT: {
                impl->peer = event.peer;
                impl->connected = true;
                impl->statusText = "NET connected";

                HelloMessage hello;
                hello.role = impl->role;
                std::vector<uint8_t> helloPacket = NetProtocol::SerializeHello(hello);
                ENetPacket* packet = enet_packet_create(
                    helloPacket.data(),
                    helloPacket.size(),
                    ENET_PACKET_FLAG_RELIABLE
                );
                enet_peer_send(impl->peer, 0, packet);
                enet_host_flush(impl->host);

                NetworkEvent networkEvent;
                networkEvent.type = NetworkEvent::Type::Connected;
                events.push_back(networkEvent);
                break;
            }

            case ENET_EVENT_TYPE_DISCONNECT: {
                impl->connected = false;
                impl->peer = nullptr;
                impl->statusText = "NET disconnected";

                NetworkEvent networkEvent;
                networkEvent.type = NetworkEvent::Type::Disconnected;
                events.push_back(networkEvent);
                break;
            }

            case ENET_EVENT_TYPE_RECEIVE: {
                std::vector<uint8_t> packetBytes(event.packet->data, event.packet->data + event.packet->dataLength);
                enet_packet_destroy(event.packet);

                if (packetBytes.empty()) {
                    break;
                }

                MessageType messageType = static_cast<MessageType>(packetBytes[0]);
                if (messageType == MessageType::Input) {
                    InputState input;
                    if (NetProtocol::DeserializeInput(packetBytes, input)) {
                        NetworkEvent networkEvent;
                        networkEvent.type = NetworkEvent::Type::InputReceived;
                        networkEvent.input = input;
                        events.push_back(networkEvent);
                    }
                } else if (messageType == MessageType::Snapshot) {
                    GameSnapshot snapshot;
                    if (NetProtocol::DeserializeSnapshot(packetBytes, snapshot)) {
                        NetworkEvent networkEvent;
                        networkEvent.type = NetworkEvent::Type::SnapshotReceived;
                        networkEvent.snapshot = std::move(snapshot);
                        events.push_back(networkEvent);
                    }
                }
                break;
            }

            case ENET_EVENT_TYPE_NONE:
            default:
                break;
        }
    }
#else
    (void)events;
#endif
}

bool NetworkManager::SendInputState(const InputState& input) {
#if BREAKOUT_HAS_ENET
    if (!impl->connected || !impl->peer) {
        return false;
    }

    std::vector<uint8_t> payload = NetProtocol::SerializeInput(input);
    ENetPacket* packet = enet_packet_create(payload.data(), payload.size(), 0);
    enet_peer_send(impl->peer, 0, packet);
    return true;
#else
    (void)input;
    return false;
#endif
}

bool NetworkManager::SendSnapshot(const GameSnapshot& snapshot) {
#if BREAKOUT_HAS_ENET
    if (!impl->connected || !impl->peer) {
        return false;
    }

    std::vector<uint8_t> payload = NetProtocol::SerializeSnapshot(snapshot);
    ENetPacket* packet = enet_packet_create(payload.data(), payload.size(), 0);
    enet_peer_send(impl->peer, 0, packet);
    enet_host_flush(impl->host);
    return true;
#else
    (void)snapshot;
    return false;
#endif
}

bool NetworkManager::IsAvailable() const {
#if BREAKOUT_HAS_ENET
    return true;
#else
    return false;
#endif
}

bool NetworkManager::IsConnected() const {
#if BREAKOUT_HAS_ENET
    return impl->connected;
#else
    return false;
#endif
}

const std::string& NetworkManager::GetStatusText() const {
    return impl->statusText;
}

NetworkRole NetworkManager::GetRole() const {
    return impl->role;
}
