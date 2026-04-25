// NetworkCore.h
#pragma once

#include <cstdint>
#include <functional>
#include <vector>

class NetworkCore {
public:
    // 数据包回调参数：data, length
    using PacketCallback = std::function<void(const uint8_t* data, size_t length)>;

    NetworkCore();
    ~NetworkCore();

    static bool GlobalInit();
    static void GlobalDeinit();

    bool StartHost(uint16_t port);
    bool Connect(const char* address, uint16_t port);
    void Disconnect();
    void Update(PacketCallback callback);

    bool IsConnected() const { return _connected; }
    bool IsHost() const { return _isHost; }

    // 发送数据包，reliable 为 true 表示可靠传输
    void SendPacket(const uint8_t* data, size_t length, bool reliable = false);

private:
    struct Impl;
    Impl* _impl = nullptr;
    bool _connected = false;
    bool _isHost = false;
};