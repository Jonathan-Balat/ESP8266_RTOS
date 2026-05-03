#ifndef __USER_SPI_H__
#define __USER_SPI_H__

#include "esp_common.h"
#include "spi_interface.h"

/********** Macros **********/
/* USER Configuration for SPI */

#define RESET_PIN    (16)   // GPIO16 is used for SPI Reset
#define SPI_SCLK_PIN (14)   // GPIO14 is used for SPI Clock
#define SPI_MOSI_PIN (13)   // GPIO13 is used for SPI Master Out Slave In
#define SPI_MISO_PIN (12)   // GPIO12 is used for SPI Master In Slave Out
#define DC_PIN       (5)    // GPIO5 is used for SPI Data/Command
#define CS_PIN       (4)    // GPIO4 is used for SPI Chip Select

/********** Prototypes **********/
void init_spi(void);

#endif /* __USER_SPI_H__ */