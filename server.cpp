#include "enet.h"
#include <stdio.h>
#include <vector>
#include "common.h"

int main()
{
    if (enet_initialize() != 0)
    {
        printf("Failed to initalize enet.\n");
        return -1;
    }

    ENetAddress address = {0};
    address.host = ENET_HOST_ANY;
    address.port = 7431;

    ENetHost *server = enet_host_create(&address, 32, 2, 0, 0);

    if (server == NULL)
    {
        printf("Failed to create server\n");
        return -1;
    }

    bool running = true;
    uint8_t entity_id = 1;
    while (running)
    {
        ENetEvent event;

        while (enet_host_service(server, &event, 1000) > 0)
        {
            switch (event.type)
            {
            case ENET_EVENT_TYPE_RECEIVE:
            {
                uint8_t *data = event.packet->data;
                MessageType type = (MessageType)data[0];
                switch (type)
                {
                case MessageType::PositionUpdate:
                {
                    enet_host_broadcast(server, 0, event.packet);
                    enet_host_flush(server);
                    break;
                }
                case MessageType::Disconnect:
                {
                    enet_peer_disconnect(event.peer, 0);
                    entity_id--;
                    if (server->connectedPeers == 0)
                    {
                        running = false;
                    }
                    break;
                }
                default:
                {
                    break;
                }
                }
                break;
            }
            case ENET_EVENT_TYPE_CONNECT:
            {
                std::vector<uint8_t> buf;
                buf.push_back(static_cast<uint8_t>(MessageType::NewConnection));
                buf.push_back(entity_id);

                ENetPacket *packet = enet_packet_create(buf.data(), sizeof(buf), ENET_PACKET_FLAG_RELIABLE);
                enet_peer_send(event.peer, 0, packet);
                enet_host_flush(server);
                printf("Sending entity id for new connection: %i.\n", entity_id);

                entity_id++;
                printf("Next entity will received id: %i\n", entity_id);
                break;
            }
            default:
            {
                break;
            }
            }
        };
    }
    enet_deinitialize();
    return 0;
}
