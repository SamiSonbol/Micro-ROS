#include <stdio.h>
#include "pico/stdlib.h"
#include "pico/cyw43_arch.h"
#include "lwip/pbuf.h"
#include "lwip/udp.h"

#include <uxr/client/profile/transport/custom/custom_transport.h>
#include "pico_w_udp_transports/pico_w_udp_transports.h"

uint16_t ROS_AGENT_UDP_PORT = 8888;
char ROS_AGENT_IP_ADDR[16] = "XXX.XXX.XXX.XXX";

uint8_t trans_recv_buff[512] = { 0 };
uint16_t trans_recv_len = 0;

void usleep(uint64_t us)
{
    sleep_us(us);
}

int clock_gettime(clockid_t unused, struct timespec *tp)
{
    uint64_t m = time_us_64();
    tp->tv_sec = m / 1000000;
    tp->tv_nsec = (m % 1000000) * 1000;
    return 0;
}

static void callback_recv(void *arg, struct udp_pcb *pcb, struct pbuf *p, const ip_addr_t *addr, u16_t port)
{
    ST_PICOW_TRANSPORT_PARAMS* params = (ST_PICOW_TRANSPORT_PARAMS*) arg;

    // cyw43_arch_lwip_begin/end should be used around calls into lwIP to ensure correct locking.
    // You can omit them if you are in a callback from lwIP. Note that when using pico_cyw_arch_poll
    // these calls are a no-op and can be omitted, but it is a good practice to use them in
    // case you switch the cyw43_arch type later.
    cyw43_arch_lwip_begin();
    if (params) {
   
        if (ip_addr_cmp(addr, &params->ipaddr)) {
            
            trans_recv_len = pbuf_copy_partial(p, trans_recv_buff, sizeof(trans_recv_buff), 0);

        };

    };
    pbuf_free(p);
    cyw43_arch_lwip_end();

};

bool picow_udp_transport_open(struct uxrCustomTransport * transport) {

    ST_PICOW_TRANSPORT_PARAMS* params = (ST_PICOW_TRANSPORT_PARAMS*) transport->args;

    if (params) {
        // cyw43_arch_lwip_begin/end should be used around calls into lwIP to ensure correct locking.
        // You can omit them if you are in a callback from lwIP. Note that when using pico_cyw_arch_poll
        // these calls are a no-op and can be omitted, but it is a good practice to use them in
        // case you switch the cyw43_arch type later.
        cyw43_arch_lwip_begin();
        params->pcb = udp_new();

        ipaddr_aton(ROS_AGENT_IP_ADDR, &(params->ipaddr));
        params->port = ROS_AGENT_UDP_PORT;

        udp_recv(params->pcb, callback_recv, params);
        cyw43_arch_lwip_end();

        return true;
    }
    else {
       
        return false;

    };

};

bool picow_udp_transport_close(struct uxrCustomTransport * transport)
{
    ST_PICOW_TRANSPORT_PARAMS* params = (ST_PICOW_TRANSPORT_PARAMS*) transport->args;

    if (params) {
        // cyw43_arch_lwip_begin/end should be used around calls into lwIP to ensure correct locking.
        // You can omit them if you are in a callback from lwIP. Note that when using pico_cyw_arch_poll
        // these calls are a no-op and can be omitted, but it is a good practice to use them in
        // case you switch the cyw43_arch type later.
        cyw43_arch_lwip_begin();
        udp_remove(params->pcb);
        cyw43_arch_lwip_end();

    };

    return true;

};

size_t picow_udp_transport_write(struct uxrCustomTransport * transport, const uint8_t *buf, size_t len, uint8_t *errcode)
{
    size_t trans_len = 0;
    *errcode = 1;   // failure

    ST_PICOW_TRANSPORT_PARAMS* params = (ST_PICOW_TRANSPORT_PARAMS*) transport->args;
    if (params) {
        // cyw43_arch_lwip_begin/end should be used around calls into lwIP to ensure correct locking.
        // You can omit them if you are in a callback from lwIP. Note that when using pico_cyw_arch_poll
        // these calls are a no-op and can be omitted, but it is a good practice to use them in
        // case you switch the cyw43_arch type later.
        cyw43_arch_lwip_begin();
        struct pbuf* p = pbuf_alloc(PBUF_TRANSPORT, len, PBUF_RAM);
        if (p) {
            uint8_t* req = (uint8_t*) p->payload;
            memcpy(req, buf, len);
            err_t error = udp_sendto(params->pcb, p, &(params->ipaddr), params->port);
            if (error == ERR_OK) {
                *errcode = 0;   // success
                trans_len = len;
            }
            pbuf_free(p);
        }
        cyw43_arch_lwip_end();
    }

    return trans_len;

};

size_t picow_udp_transport_read(struct uxrCustomTransport * transport, uint8_t *buf, size_t len, int timeout, uint8_t *errcode)
{
    size_t recv_len = 0;
    *errcode = 1;   // failure

    #if PICO_CYW43_ARCH_POLL
        // if you are using pico_cyw43_arch_poll, then you must poll periodically from your
        // main loop (not from a timer) to check for WiFi driver or lwIP work that needs to be done.
        cyw43_arch_poll();
    #endif

    ST_PICOW_TRANSPORT_PARAMS* params = (ST_PICOW_TRANSPORT_PARAMS*) transport->args;
    if (params && trans_recv_len > 0) {
        // cyw43_arch_lwip_begin/end should be used around calls into lwIP to ensure correct locking.
        // You can omit them if you are in a callback from lwIP. Note that when using pico_cyw_arch_poll
        // these calls are a no-op and can be omitted, but it is a good practice to use them in
        // case you switch the cyw43_arch type later.
        cyw43_arch_lwip_begin();
        if (trans_recv_len >= len) {
            recv_len = len;
            *errcode = 0;   // success
        }
        else {
            recv_len = trans_recv_len;
        }
        memcpy(buf, trans_recv_buff, recv_len);
       
        trans_recv_len = 0;

        cyw43_arch_lwip_end();

    };

    return recv_len;
    
};

bool initialize_udp_transport(const uint16_t ros_agent_udp_port, const char* ros_agent_ip_address) {

    ROS_AGENT_UDP_PORT = ros_agent_udp_port;

    strncpy(ROS_AGENT_IP_ADDR, ros_agent_ip_address, sizeof(ROS_AGENT_IP_ADDR) - 1);
    ROS_AGENT_IP_ADDR[sizeof(ROS_AGENT_IP_ADDR) - 1] = '\0';
    int result = rmw_uros_set_custom_transport(false, &picow_params, picow_udp_transport_open, picow_udp_transport_close, picow_udp_transport_write, picow_udp_transport_read);
    if(result == 0) { return true; };
    return false;

};