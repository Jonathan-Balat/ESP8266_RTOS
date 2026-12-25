#ifndef __USER_WIFI_H__
#define __USER_WIFI_H__

#include "esp_common.h"



/********** MACROS **********/
#ifndef WIFI_SSID
#define WIFI_SSID "DefaultSSID"
#endif

#ifndef WIFI_PASS
#define WIFI_PASS "DefaultPassword"
#endif

#ifndef HOST_SSID
#define HOST_SSID "DefaultHostSSID"
#endif

#ifndef HOST_PASS
#define HOST_PASS "DefaultHostPassword"
#endif

/********** PROTOTYPES **********/

extern void wifi_event_handler(System_Event_t* event);
extern bool init_wifi(void);
extern void init_wifi_host(void);
extern bool wifi_set_ssid(const char* ssid);
extern bool wifi_set_pass(const char* pass);

/* TCP PROTOCOL */
extern bool init_wifi_tcp_server(void);

#endif /* __USER_WIFI_H__ */