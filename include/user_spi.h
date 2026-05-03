#ifndef __USER_SPI_H__
#define __USER_SPI_H__

#include "esp_common.h"
#include "spi_interface.h"

/********** Macros **********/
/* USER Configuration for SPI */

#define PIN_RESET    (16)   // GPIO16 is used for SPI Reset
#define PIN_SPI_SCLK (14)   // GPIO14 is used for SPI Clock
#define PIN_SPI_MOSI (13)   // GPIO13 is used for SPI Master Out Slave In
#define PIN_SPI_MISO (12)   // GPIO12 is used for SPI Master In Slave Out
#define PIN_DC       (5)    // GPIO5 is used for SPI Data/Command
#define PIN_CS       (4)    // GPIO4 is used for SPI Chip Select

/********** Prototypes **********/
void init_spi(void);

#endif /* __USER_SPI_H__ */