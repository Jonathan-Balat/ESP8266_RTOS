#include "middleware/user_tcp.h"

static struct espconn tcp_instance;
static esp_tcp tcp_proto;

static uint32_t keepAlive = 60;
static uint32_t keepAliveInterval = 10;
static uint32_t keepAliveCount = 10;
/**
 * @brief Initialize the TCP client.
 *
 * @return true if initialization is successful, false otherwise.
 */
bool init_tcp_client(void)
{    
    // Clear config to be redone.
    memset(&tcp_instance, 0, sizeof(struct espconn));

    /* Configure initial TCP state */
    tcp_instance.type = ESPCONN_TCP;
    tcp_instance.state = ESPCONN_NONE;
    
    // Redundant but okay.
    memset(&tcp_proto, 0, sizeof(esp_tcp));
   
    /* Configure Local Port */
    tcp_proto.local_port = 3333; // espconn_port(); // Auto Assigns port.
    
    /* Register TCP Connection Callbacks */
    tcp_proto.connect_callback = tcp_conn_cb;
    tcp_proto.reconnect_callback = tcp_recon_cb;
    tcp_proto.disconnect_callback = tcp_discon_cb;

    tcp_instance.proto.tcp = &tcp_proto;
    
    /* Register Communication Callbacks */
    tcp_instance.recv_callback = tcp_recv_cb;
    tcp_instance.sent_callback = tcp_sent_cb;

    /* Accept configuration and start listening */
    sint8 res = espconn_accept(&tcp_instance);
    if (res != ESPCONN_OK)
    {
        printf("TCP Client: espconn_accept failed with error code %d\n", res);
        return false;
    }

    printf("TCP Client: Listening on port %d\n", tcp_instance.proto.tcp->local_port);
    return true;
}

/********** API Functions **********/
void send_tcp_message(const char* message)
{    
    if (tcp_instance.state == ESPCONN_CONNECT)
    {
        espconn_sent(&tcp_instance, (uint8*)message, strlen(message));
    }
}

/********** Callback Functions **********/
void tcp_conn_cb(void *arg) // TODO: Evaluate this usage.
{
    const char ack_msg[] = "Connected to ESP!";
    uint8_t status = 0x0;
    printf("TCP Client: Connected to server (conn=0x%p)\n", &tcp_instance);

    status = espconn_set_opt(&tcp_instance, (ESPCONN_REUSEADDR | ESPCONN_NODELAY | ESPCONN_KEEPALIVE));
    printf("STATUS SET espconn_set_opt = %d\n", status);
    
    espconn_set_keepalive(&tcp_instance, ESPCONN_KEEPIDLE, &keepAlive); 
    espconn_set_keepalive(&tcp_instance, ESPCONN_KEEPINTVL, &keepAliveInterval);
    espconn_set_keepalive(&tcp_instance, ESPCONN_KEEPCNT, &keepAliveCount);
    
    // TODO: Revise to send ACK instead.
    espconn_sent(&tcp_instance, (uint8*)ack_msg, strlen(ack_msg));
}

void tcp_recon_cb(void *arg, sint8 err)
{
    printf("TCP Client: Connection failed. Error code: %d\n", err);
}

void tcp_discon_cb(void *arg)
{
    // struct espconn *conn = (struct espconn *)arg;
    printf("TCP Client: Disconnected from server (conn=%p)\n", &tcp_instance);
}

void tcp_recv_cb(void *arg, char *pdata, unsigned short len)
{
    // struct espconn *conn = (struct espconn *)arg;
    printf("TCP Client: received %d bytes: %s\n", len, pdata);

    parse_data((const uint8_t *)pdata, len);

    /* TODO: Optional, send ACK */
    espconn_sent(&tcp_instance, (uint8*)pdata, len);
    // send_tcp_message(pdata);
}

void tcp_sent_cb(void* arg)
{
    printf("TCP Client: data sent (conn=%p)\n", &tcp_instance);
}