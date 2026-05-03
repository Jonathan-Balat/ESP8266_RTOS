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

int spi_write_bytes(const uint8_t *buf, size_t len)
{
    // PSEUDO-CODE: replace fields with your SpiData struct fields
    SpiData tx;
    tx.data = (uint32_t *)buf; // <-- adjust type & cast per your SpiData
    tx.dataLen = (uint32_t)len;
    // tx.flags = ...  // e.g., CS control or clock polarity if available

    int rc = SPIMasterSendData(SpiNum_HSPI, &tx);
    return rc;
}


int spi_read_bytes(uint8_t *buf, size_t len)
{
    // PSEUDO-CODE: replace fields with your SpiData struct fields
    SpiData rx;
    rx.data = (uint32_t *)buf; // <-- adjust type & cast per your SpiData
    rx.dataLen = (uint32_t)len;
    // rx.flags = ...  // e.g., CS control or clock polarity if available

    int rc = SPIMasterReceiveData(SpiNum_HSPI, &rx);
    return rc;
}