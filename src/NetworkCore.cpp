// NetworkCore.cpp
#include "NetworkCore.h"
#include <enet/enet.h>
#include <cstring>

struct NetworkCore::Impl {
    ENetHost* host = nullptr;
    ENetPeer* peer = nullptr;
};

static bool g_enetInitialized = false;

bool NetworkCore::GlobalInit() {
    if (!g_enetInitialized) {
        if (enet_initialize() != 0) return false;
        g_enetInitialized = true;
    }
    return true;
}

void NetworkCore::GlobalDeinit() {
    if (g_enetInitialized) {
        enet_deinitialize();
        g_enetInitialized = false;
    }
}

NetworkCore::NetworkCore() {
    _impl = new Impl();
    GlobalInit();
}

NetworkCore::~NetworkCore() {
    Disconnect();
    delete _impl;
}

bool NetworkCore::StartHost(uint16_t port) {
    ENetAddress addr;
    addr.host = ENET_HOST_ANY;
    addr.port = port;
    _impl->host = enet_host_create(&addr, 1, 2, 0, 0);
    if (!_impl->host) return false;
    _isHost = true;
    return true;
}

bool NetworkCore::Connect(const char* address, uint16_t port) {
    _impl->host = enet_host_create(nullptr, 1, 2, 0, 0);
    if (!_impl->host) return false;
    ENetAddress addr;
    enet_address_set_host(&addr, address);
    addr.port = port;
    _impl->peer = enet_host_connect(_impl->host, &addr, 2, 0);
    if (!_impl->peer) return false;
    _isHost = false;
    return true;
}

void NetworkCore::Disconnect() {
    if (_impl->peer) {
        enet_peer_disconnect(_impl->peer, 0);
        ENetEvent event;
        while (enet_host_service(_impl->host, &event, 100) > 0) {
            if (event.type == ENET_EVENT_TYPE_DISCONNECT) break;
        }
        _impl->peer = nullptr;
    }
    if (_impl->host) {
        enet_host_destroy(_impl->host);
        _impl->host = nullptr;
    }
    _connected = false;
}

void NetworkCore::Update(PacketCallback callback) {
    if (!_impl->host) return;
    ENetEvent event;
    while (enet_host_service(_impl->host, &event, 0) > 0) {
        switch (event.type) {
            case ENET_EVENT_TYPE_CONNECT:
                if (_isHost) _impl->peer = event.peer;
                _connected = true;
                break;
            case ENET_EVENT_TYPE_RECEIVE:
                if (callback) {
                    callback(event.packet->data, event.packet->dataLength);
                }
                enet_packet_destroy(event.packet);
                break;
            case ENET_EVENT_TYPE_DISCONNECT:
                _connected = false;
                _impl->peer = nullptr;
                break;
        }
    }
}

void NetworkCore::SendPacket(const uint8_t* data, size_t length, bool reliable) {
    if (!_impl->peer || !_connected) return;
    ENetPacket* packet = enet_packet_create(data, length,
        reliable ? ENET_PACKET_FLAG_RELIABLE : ENET_PACKET_FLAG_UNSEQUENCED);
    enet_peer_send(_impl->peer, 0, packet);
}