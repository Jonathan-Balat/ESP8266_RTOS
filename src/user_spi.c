#include "user_spi.h"


void init_spi(void)
{
    SpiAttr spi_attr = {
        .mode = SpiMode_Master,
        .subMode = SpiSubMode_0,
        .speed = 1000000, // 1 MHz
        .bitOrder = SpiBitOrder_MSBFirst
    };

    SPIInit(SpiNum_HSPI, &spi_attr);
}