#pragma once

#include "NetProtocol.h"

#include <memory>
#include <string>
#include <vector>

struct NetworkEvent {
    enum class Type {
        Connected,
        Disconnected,
        InputReceived,
        SnapshotReceived
    };

    Type type = Type::Connected;
    InputState input;
    GameSnapshot snapshot;
};

class NetworkManager {
public:
    NetworkManager();
    ~NetworkManager();

    bool StartHost(uint16_t port);
    bool StartClient(const std::string& hostName, uint16_t port);
    void Service(std::vector<NetworkEvent>& events);

    bool SendInputState(const InputState& input);
    bool SendSnapshot(const GameSnapshot& snapshot);

    bool IsAvailable() const;
    bool IsConnected() const;
    const std::string& GetStatusText() const;
    NetworkRole GetRole() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};
