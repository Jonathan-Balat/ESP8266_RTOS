#include "middleware/user_tcp_server.h"

typedef enum
{
    TCP_SVR_TASK_INIT = 0,
    TCP_SVR_TASK_RUNNING,
    TCP_SVR_TASK_DISCONNECT,
    TCP_SVR_TASK_MAX
} eTcpServerTask;

#define TCP_PORT_DEFAULT    (3333)

#define TCP_REG_ALL_PORTS    (0)
#define TCP_REG_ONE_PORT     (1)

static struct espconn tcp_server_instance;
static esp_tcp tcp_proto;
static eTcpServerTask tcp_server_task = TCP_SVR_TASK_INIT;

static uint32_t tcpClientTimeoutMax = 7200; // Maximum TCP client timeout in seconds.
static bool portAutoAssign = false;

/**
 * @brief Initialize the TCP Server.
 * @details Initializes the TCP Server and prepares it to accept incoming connections.
 *          The server may auto assign port or use the default port specified in TCP_PORT_DEFAULT.
 *          The server will also register necessary callbacks for connection, disconnection, and data reception.
 *          The server also assigns a default timeout to all connections at tcpClientTimeoutMax seconds.
 *
 * @return true if initialization is successful, false otherwise.
 */
bool init_tcp_server(void)
{    
    // Clear config to be redone.
    memset(&tcp_server_instance, 0, sizeof(struct espconn));

    /* Configure initial TCP state */
    tcp_server_instance.type = ESPCONN_TCP;
    tcp_server_instance.state = ESPCONN_NONE;
    
    // Redundant but okay.
    memset(&tcp_proto, 0, sizeof(esp_tcp));
   
    /* Configure Local Port */
    tcp_proto.local_port = (portAutoAssign) ? espconn_port() : TCP_PORT_DEFAULT;
    
    /* Register TCP Connection Callbacks */
    tcp_proto.connect_callback = tcp_conn_cb;
    tcp_proto.reconnect_callback = tcp_recon_cb;
    tcp_proto.disconnect_callback = tcp_discon_cb;

    tcp_server_instance.proto.tcp = &tcp_proto;
    
    /* Register Communication Callbacks */
    tcp_server_instance.recv_callback = tcp_recv_cb;
    tcp_server_instance.sent_callback = tcp_sent_cb;

    /* Accept configuration and start listening */
    sint8 res = espconn_accept(&tcp_server_instance);
    if (res != ESPCONN_OK)
    {
        printf("TCP Server: espconn_accept failed with error code %d\n", res);
        return false;
    }

    res = espconn_regist_time(&tcp_server_instance, tcpClientTimeoutMax, TCP_REG_ALL_PORTS);
    if (res != ESPCONN_OK)
    {
        printf("TCP Server: espconn_regist_time failed\n");
        return false;
    }

    printf("TCP Server: Listening on port %d\n", tcp_server_instance.proto.tcp->local_port);
    return true;
}

/********** API Functions **********/
void send_tcp_message(const char* message)
{    
    if (tcp_server_instance.state == ESPCONN_CONNECT)
    {
        espconn_sent(&tcp_server_instance, (uint8*)message, strlen(message));
    }
}

bool tcp_server_is_active(void)
{
    return (tcp_server_instance.state != ESPCONN_NONE) && (tcp_server_instance.state != ESPCONN_CLOSE);
}

/********** TCP SERVER STATES **********/
uint8_t tcp_server_execute_task(void)
{
    uint8_t task_result = 0x0;
    switch (tcp_server_task)
    {
        case TCP_SVR_TASK_INIT:
            if (!tcp_server_is_active())
            {
                if (init_tcp_server())
                {
                    tcp_server_task = TCP_SVR_TASK_RUNNING;
                }
            }
            break;
        
        case TCP_SVR_TASK_RUNNING:
            // What happens when...
            // Running then no response (dropped)
            // Just running, no issues. Ping?
            // Just running, user requests Send Message. Return sent success.
            // Just running, receive message. Parse and hand off to appropriate handler.
            //
            break;

        case TCP_SVR_TASK_DISCONNECT:
            break;
        
        default:
            // TODO: Hard reinitialize TCP in this case.
            task_result = 0xFF;
            break;
    }
    return task_result;
}

/********** Callback Functions **********/
void tcp_conn_cb(void *arg)
{
    const char ack_msg[] = "Connected to ESP!";
    uint8_t status = 0x0;
    printf("TCP Server: Connected to server (conn=0x%p)\n", &tcp_server_instance);

    status = espconn_set_opt(&tcp_server_instance, (ESPCONN_REUSEADDR | ESPCONN_NODELAY));
    printf("STATUS SET espconn_set_opt = %d\n", status);
   
    // TODO: Revise to send ACK instead.
    espconn_sent(&tcp_server_instance, (uint8*)ack_msg, strlen(ack_msg));
}

void tcp_recon_cb(void *arg, sint8 err)
{
    printf("TCP Server: Connection failed. Error code: %d\n", err);
}

void tcp_discon_cb(void *arg)
{
    // struct espconn *conn = (struct espconn *)arg;
    printf("TCP Server: Disconnected from server (conn=%p)\n", &tcp_server_instance);
}

void tcp_recv_cb(void *arg, char *pdata, unsigned short len)
{
    // struct espconn *conn = (struct espconn *)arg;
    printf("TCP Server: received %d bytes: %s\n", len, pdata);

    parse_data((const uint8_t *)pdata, len);

    /* TODO: Optional, send ACK */
    espconn_sent(&tcp_server_instance, (uint8*)pdata, len);
    // send_tcp_message(pdata);
}

void tcp_sent_cb(void* arg)
{
    printf("TCP Server: data sent (conn=%p)\n", &tcp_server_instance);
}