//This .h file and its respective .c file were taken directly from https://github.com/kageorochi/microrosPicoW?tab=MIT-1-ov-file
//I found him from his youtube video https://www.youtube.com/watch?v=wbfsXdfcl2k&t=183s
//All credits go to him, i only added a function, renamed the file and edited the include path and added pragma once so the files can fit my build

#pragma once

#include <stdio.h>
#include <stdint.h>

#include <uxr/client/profile/transport/custom/custom_transport.h>
#include "pico/cyw43_arch.h"
#include "lwip/pbuf.h"
#include "lwip/udp.h"

#ifdef __cplusplus
extern "C"
{
#endif

extern uint16_t ROS_AGENT_UDP_PORT;
extern char ROS_AGENT_IP_ADDR[16];

typedef struct {
    struct udp_pcb* pcb;
    ip_addr_t ipaddr;
    uint16_t port;
} ST_PICOW_TRANSPORT_PARAMS;

static ST_PICOW_TRANSPORT_PARAMS picow_params = { 0 };

bool picow_udp_transport_open(struct uxrCustomTransport * transport);
bool picow_udp_transport_close(struct uxrCustomTransport * transport);
size_t picow_udp_transport_write(struct uxrCustomTransport* transport, const uint8_t * buf, size_t len, uint8_t * err);
size_t picow_udp_transport_read(struct uxrCustomTransport* transport, uint8_t* buf, size_t len, int timeout, uint8_t* err);

bool initialize_udp_transport(const uint16_t ros_agent_udp_port, const char* ros_agent_ip_address);

#ifdef __cplusplus
}
#endif
