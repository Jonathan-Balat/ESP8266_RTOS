#include "user_spi.h"
#include "spi_interface.h"
#include "string.h"
#include "esp8266/eagle_soc.h"


#define DELAY_MS(x_ms) (x_ms / portTICK_RATE_MS) 
#define SPI_SCLK_PIN 14
#define SPI_MOSI_PIN 13
#define SPI_MISO_PIN 12
#define PIN_CS 15
#define PIN_DC 5

static uint32_t data_to_send[2] = {0xAA112233, 0x445566FF};
static uint32_t data_received[2] = {0x00000000, 0x00000000};
static uint32_t dummyaddress = 0x11223344; // No address for this test

void init_spi(void)
{
    SpiAttr spi_attr = {
        .mode = SpiMode_Master,
        .subMode = SpiSubMode_0,   // CPOL=0, CPHA=0
        .speed = SpiSpeed_10MHz,
        .bitOrder = SpiBitOrder_MSBFirst,
    };

    // Initialize pins for HSPI usage.
    // SET_PERI_REG_MASK(DPORT_PERIP_CLK_EN, DPORT_SPI_CLK_EN);
    WRITE_PERI_REG(PERIPHS_IO_MUX, 0x105); // Not sure what sets this, based on techref manual.
    gpio_pin_reconfigure(SPI_MISO_PIN, FUNC_HSPIQ_MISO); // GPIO12 as SPI MISO
    gpio_pin_reconfigure(SPI_MOSI_PIN, FUNC_HSPID_MOSI); // GPIO13 as SPI MOSI 
    gpio_pin_reconfigure(SPI_SCLK_PIN, FUNC_HSPI_CLK); // GPIO14 as SPI Clock
    gpio_pin_reconfigure(PIN_CS, FUNC_HSPI_CS0); // GPIO15 as SPI CS0

    // Initialize SPI peripheral with specified pins
    SPIInit(SpiNum_HSPI, &spi_attr);
}

void spi_sample_data(void)
{
    uint32_t value = 0xD3D4D5D6; 
    uint32_t sendData[8] ={ 0 }; 
    SpiData spiData; 

    memset(sendData, 0, sizeof(sendData)); 
    sendData[0] = 0xA1B1C1D1; 
    sendData[1] = 0xA2B2C2D2; 
    sendData[2] = 0xA3B3C3D3; 
    sendData[3] = 0xA4B4C4D4; 
    sendData[4] = 0xA5B5C5D5; 
    sendData[5] = 0xA6B6C6D6; 
    sendData[6] = 0xA7B7C7D7; 
    sendData[7] = 0xA8B8C8D8; 

    spiData.cmd = MASTER_WRITE_DATA_TO_SLAVE_CMD; 
    spiData.cmdLen = 1; 
    spiData.addr = &value; 
    spiData.addrLen = 4; 
    spiData.data = sendData; 
    spiData.dataLen = 32; 
    SPIMasterSendData(SpiNum_HSPI, &spiData); 
}

void spi_test_loop(void)
{
    uint32_t *pAddr = &dummyaddress;
    uint32_t *data_send = &data_to_send[0];
    uint32_t *data_receive = &data_received[0];

    SpiData spi_data_write = {
        .cmd = 0, // No command
        .cmdLen = 0,
        .addr = NULL, // No address
        .addrLen = 0,
        .data = data_send, // Will point to data buffer
        .dataLen = sizeof(data_to_send), // Send one byte at a time
    };
    printf("Data Bytes to send:  %d\n", spi_data_write.dataLen);
    SpiData spi_data_read = {
        .cmd = 0, // No command
        .cmdLen = 0,
        .addr = NULL, // No address
        .addrLen = 0,
        .data = data_receive, // Will point to data buffer
        .dataLen = sizeof(data_received), // Send one byte at a time
    };
    printf("Data Bytes to receive:  %d\n", spi_data_read.dataLen);

    
    printf("Bytes to Send: ");
    for (int i = 0; i < 2; i++)
    {
        printf("0x%08X ", spi_data_write.data[i]);
    }
    printf("\n");
    
    
    // Send data over MOSI Line
    if (SPIMasterSendData(SpiNum_HSPI, &spi_data_write) == -1)
    {
        printf("Failed to send data over SPI.\n");
        return;
    }
    

    // Sample data at MISO Line
    if (SPIMasterRecvData(SpiNum_HSPI, &spi_data_read) == -1)
    {
        printf("Failed to receive data over SPI.\n");
        return;
    }
    
    vTaskDelay(DELAY_MS(100)); // Delay to allow slave to process data

    // Print received data
    printf("Received Data: ");
    for (int i = 0; i < 2; i++)
    {
        printf("0x%08X ", data_received[i]);
    }
    printf("\n");
}
