#pragma once

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

enum class MessageType : uint8_t {
    Hello = 1,
    Input = 2,
    Snapshot = 3
};

enum class NetworkRole : uint8_t {
    Offline = 0,
    Host = 1,
    Client = 2
};

struct InputState {
    uint32_t sequence = 0;
    float moveAxis = 0.0f;
    uint8_t launchPressed = 0;
    uint8_t pausePressed = 0;
    uint8_t restartPressed = 0;
};

struct GameSnapshot {
    uint32_t snapshotId = 0;
    uint8_t gameState = 0;
    int32_t topScore = 0;      // Pong: 上方得分
    int32_t bottomScore = 0;   // Pong: 下方得分
    float paddleTopX = 0.0f;
    float paddleBottomX = 0.0f;
    float ballX = 0.0f;
    float ballY = 0.0f;
    float ballSpeedX = 0.0f;
    float ballSpeedY = 0.0f;
    uint8_t ballLaunched = 0;
};

struct HelloMessage {
    NetworkRole role = NetworkRole::Offline;
};

namespace NetProtocol {
    template <typename T>
    inline void AppendValue(std::vector<uint8_t>& buffer, const T& value) {
        size_t offset = buffer.size();
        buffer.resize(offset + sizeof(T));
        std::memcpy(buffer.data() + offset, &value, sizeof(T));
    }

    template <typename T>
    inline bool ReadValue(const std::vector<uint8_t>& buffer, size_t& offset, T& value) {
        if (offset + sizeof(T) > buffer.size()) {
            return false;
        }
        std::memcpy(&value, buffer.data() + offset, sizeof(T));
        offset += sizeof(T);
        return true;
    }

    inline std::vector<uint8_t> SerializeHello(const HelloMessage& hello) {
        std::vector<uint8_t> buffer;
        buffer.reserve(2);
        AppendValue(buffer, MessageType::Hello);
        AppendValue(buffer, hello.role);
        return buffer;
    }

    inline bool DeserializeHello(const std::vector<uint8_t>& buffer, HelloMessage& hello) {
        size_t offset = 0;
        MessageType type = MessageType::Hello;
        if (!ReadValue(buffer, offset, type) || type != MessageType::Hello) {
            return false;
        }
        return ReadValue(buffer, offset, hello.role);
    }

    inline std::vector<uint8_t> SerializeInput(const InputState& input) {
        std::vector<uint8_t> buffer;
        buffer.reserve(32);
        AppendValue(buffer, MessageType::Input);
        AppendValue(buffer, input.sequence);
        AppendValue(buffer, input.moveAxis);
        AppendValue(buffer, input.launchPressed);
        AppendValue(buffer, input.pausePressed);
        AppendValue(buffer, input.restartPressed);
        return buffer;
    }

    inline bool DeserializeInput(const std::vector<uint8_t>& buffer, InputState& input) {
        size_t offset = 0;
        MessageType type = MessageType::Hello;
        if (!ReadValue(buffer, offset, type) || type != MessageType::Input) {
            return false;
        }
        return ReadValue(buffer, offset, input.sequence) &&
               ReadValue(buffer, offset, input.moveAxis) &&
               ReadValue(buffer, offset, input.launchPressed) &&
               ReadValue(buffer, offset, input.pausePressed) &&
               ReadValue(buffer, offset, input.restartPressed);
    }

    inline std::vector<uint8_t> SerializeSnapshot(const GameSnapshot& snapshot) {
        std::vector<uint8_t> buffer;
        buffer.reserve(128);
        AppendValue(buffer, MessageType::Snapshot);
        AppendValue(buffer, snapshot.snapshotId);
        AppendValue(buffer, snapshot.gameState);
        AppendValue(buffer, snapshot.topScore);
        AppendValue(buffer, snapshot.bottomScore);
        AppendValue(buffer, snapshot.paddleTopX);
        AppendValue(buffer, snapshot.paddleBottomX);
        AppendValue(buffer, snapshot.ballX);
        AppendValue(buffer, snapshot.ballY);
        AppendValue(buffer, snapshot.ballSpeedX);
        AppendValue(buffer, snapshot.ballSpeedY);
        AppendValue(buffer, snapshot.ballLaunched);
        return buffer;
    }

    inline bool DeserializeSnapshot(const std::vector<uint8_t>& buffer, GameSnapshot& snapshot) {
        size_t offset = 0;
        MessageType type = MessageType::Hello;
        if (!ReadValue(buffer, offset, type) || type != MessageType::Snapshot) {
            return false;
        }

        if (!ReadValue(buffer, offset, snapshot.snapshotId) ||
            !ReadValue(buffer, offset, snapshot.gameState) ||
            !ReadValue(buffer, offset, snapshot.topScore) ||
            !ReadValue(buffer, offset, snapshot.bottomScore) ||
            !ReadValue(buffer, offset, snapshot.paddleTopX) ||
            !ReadValue(buffer, offset, snapshot.paddleBottomX) ||
            !ReadValue(buffer, offset, snapshot.ballX) ||
            !ReadValue(buffer, offset, snapshot.ballY) ||
            !ReadValue(buffer, offset, snapshot.ballSpeedX) ||
            !ReadValue(buffer, offset, snapshot.ballSpeedY) ||
            !ReadValue(buffer, offset, snapshot.ballLaunched)) {
            return false;
        }

        return true;
    }

    inline std::string RoleToString(NetworkRole role) {
        switch (role) {
            case NetworkRole::Host:
                return "Host";
            case NetworkRole::Client:
                return "Client";
            case NetworkRole::Offline:
            default:
                return "Offline";
        }
    }
}
