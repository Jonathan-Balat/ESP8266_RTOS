#ifndef __LCD_H__
#define __LCD_H__

#include "esp_common.h"
#include "freertos/FreeRTOS.h"


/********** DEFINES **********/

/********** FUNCTION PROTOTYPES **********/
extern int send_command(uint8_t cmd);
extern int send_data(const uint8_t *data, size_t len);


#endif // __LCD_H__