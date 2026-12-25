#include "user_uart.h"

/* Globals */
// ISR-safe ring buffer for received bytes
static volatile uint8_t uart_rx_buf[128];
static volatile uint16_t uart_rx_head = 0;
static volatile uint16_t uart_rx_tail = 0;

static UART_ConfigTypeDef uart_config =
    {
        .baud_rate = USER_BAUD_RATE,
        .data_bits = USER_DATA_BITS,
        .parity = USER_PARITY,
        .stop_bits = USER_STOP_BITS,
        .flow_ctrl = USER_FLOW_CTRL,
        .UART_RxFlowThresh = USER_RX_FLOW_THRESH,
        .UART_InverseMask = USER_LINE_INVERSION
    };

/**
 * @brief Initializes the UART communication interface.
 * @details This function configures UART0 with the specified parameters, sets it as the 
 *      default print port, clears FIFOs, and enables RX FIFO timeout interrupts. 
 *      It also registers a custom interrupt handler for UART RX and enables UART 
 *      interrupts globally.
 *      
 *          Configuration details:
 *          - Baud rate: 115200
 *          - Data bits: 8
 *          - Parity: None
 *          - Stop bits: 1
 *          - Flow control: None
 *          - RX flow threshold: 120
 *          - Line inversion: None
 *
 * @note Ensure that the custom interrupt handler `uart_rx_handler` is defined 
 *       elsewhere in the codebase.
 */
void init_uart(void)
{
    // Apply UART configuration to UART0
    UART_ParamConfig(USER_UART_NUM, &uart_config);

    // Set UART0 as the print port
    UART_SetPrintPort(USER_UART_NUM);

    // Optional: Clear FIFOs
    UART_ResetFifo(USER_UART_NUM);

    UART_ClearIntrStatus(USER_UART_NUM, UART_INTR_ALL); // Clear all interrupt status

    UART_SetIntrEna(USER_UART_NUM, UART_INTR_RXFIFO_TOUT); // Enable RX FIFO timeout interrupt

    // Register a custom interrupt handler for UART RX
    UART_intr_handler_register(uart_rx_handler, NULL);

    // Enable UART interrupts globally
    ETS_UART_INTR_ENABLE();
    
    printf("UART communication initialized!\n");
}


void uart_rx_handler(void* arg)
{
    uint8_t received_char = 0;
    uint16_t next = 0;

    // Read all available data from the RX FIFO and push into ring buffer (ISR-safe)
    while ((READ_PERI_REG(UART_STATUS(USER_UART_NUM))>>UART_RXFIFO_CNT_S) & UART_RXFIFO_CNT)
    {
        received_char = READ_PERI_REG(UART_FIFO(USER_UART_NUM)) & 0xFF;

        if (received_char == '\n' || received_char == '\r')
        {
            // Optional: Handle line endings if needed (e.g., process complete lines)
            // For now, we just print the received character and continue.
            continue;
        }

        // printf("RECEIVED = %c (%X)\n", received_char, received_char);

        // TODO: Factor out this generic reading approach.
        // Checks if index is reaching the last index, wraps around if so.
        next = (uart_rx_head + 1) % sizeof(uart_rx_buf);

        if (next != uart_rx_tail)
        { // avoid buffer overrun (drop on full)
            uart_rx_buf[uart_rx_head] = received_char;
            uart_rx_head = next;
        }
    }

    // Clear the RX FIFO timeout and RX FIFO full interrupt flags
    UART_ClearIntrStatus(USER_UART_NUM, UART_INTR_RXFIFO_TOUT | UART_INTR_RXFIFO_FULL);
}

void uart_process_rx(void)
{
    while (uart_rx_tail != uart_rx_head)
    {
        uint8_t ch = uart_rx_buf[uart_rx_tail];
        uart_rx_tail = (uart_rx_tail + 1) % sizeof(uart_rx_buf);

        // Safe: printf runs outside ISR and uses the UART print port
        printf("Received: %c\n", ch);
        
        // TODO: Retrieve data in array of bytes for processing.
    }
}
