#include "application/lcd.h"
#include "freertos/FreeRTOS.h"
#include "user_spi.h"
#include "user_gpio.h"


#define SCREEN_WIDTH    (480)
#define SCREEN_HEIGHT   (320)

// ---- Chunk size: pick a value that divides TFT_WIDTH for simple math ----
#define CHUNK_PIXELS 32       // 32 divides 480 (480/32 = 15)
#define CHUNK_BYTES  (CHUNK_PIXELS * 2)


static inline void cs_select(void)   { gpio_pin_value_clear(1<<PIN_CS); }
static inline void cs_deselect(void) { gpio_pin_value_set(1<<PIN_CS); }
static inline void dc_command(void)  { gpio_pin_value_clear(1<<PIN_DC); }
static inline void dc_data(void)     { gpio_pin_value_set(1<<PIN_DC); }


void reset_display(void);
int ili9488_init_sequence(void);
int draw_rect(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint8_t r, uint8_t g, uint8_t b);

/********** API *********/
int ili9488_test_init(void)
{
    // 1. Configure GPIOs used (DC, CS, RST)
    // GPIO16 is a special pin, so we use its explicit functions to set it up.
    gpio16_output_conf();
    gpio16_output_set(1);

    // Set GPIO4 and GPIO5 as HIGH outputs for SPI CS and DC pins
    gpio_pin_mode_output_set((1<<PIN_CS) | (1<<PIN_DC));
    gpio_pin_value_set((1<<PIN_CS) | (1<<PIN_DC));

    // 2. Default lines
    cs_deselect();
    dc_data();      // default high

    // 3. Initialize SPI peripheral (call your SPIInit earlier)
    // Assume SPIInit(...) has already been called by your init_spi()

    // 4. Reset
    reset_display();

    // 5. Run controller init sequence
    if (ili9488_init_sequence() != 0) return -1;

    // 6. Small test rectangle (center)
    uint16_t cx = SCREEN_WIDTH / 2;
    uint16_t cy = SCREEN_HEIGHT / 2;
    uint16_t x0 = (uint16_t)(cx - 5);
    uint16_t y0 = (uint16_t)(cy - 5);
    uint16_t x1 = (uint16_t)(cx + 4);
    uint16_t y1 = (uint16_t)(cy + 4);

    if (draw_rect(x0, y0, x1, y1, 255, 0, 0) != 0) {    // red square
        return -1;
    }

    // Optionally fill the entire screen after verifying the rectangle
    // fill_screen(255, 0, 0);

    return 0;
}

/********** FUNCTIONS **********/
int send_command(uint8_t cmd)
{
    dc_command();
    cs_select();
    int rc = spi_write_bytes(&cmd, 1);
    cs_deselect();
    return rc;
}

int send_data(const uint8_t *data, size_t len)
{
    dc_data();
    cs_select();
    int rc = spi_write_bytes(data, len);
    cs_deselect();
    return rc;
}

void reset_display(void)
{
    // Reset LOW then HIGH
    gpio16_output_set(0);
    vTaskDelay(DELAY_MS(10));
    gpio16_output_set(1);
    // Datasheet recommends a delay after reset and after sleep out
    vTaskDelay(DELAY_MS(120));
}


/********** LCD FUNCTIONS **********/
int ili9488_init_sequence(void)
{
    // Sleep Out (0x11)
    if (send_command(0x11) != 0) return -1;
    vTaskDelay(DELAY_MS(120));

    // Pixel Format Set (0x3A): 0x55 = 16bit (RGB565)
    if (send_command(0x3A) != 0) return -1;
    uint8_t pixfmt = 0x55;
    if (send_data(&pixfmt, 1) != 0) return -1;

    // MADCTL (0x36): try 0x00 initially (adjust if orientation/colors wrong)
    if (send_command(0x36) != 0) return -1;
    uint8_t madctl = 0x00;
    if (send_data(&madctl, 1) != 0) return -1;

    // Display ON (0x29)
    if (send_command(0x29) != 0) return -1;
    vTaskDelay(DELAY_MS(20));

    return 0;
}

int set_window(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
    uint8_t buf4[4];

    // Column Address Set (0x2A)
    if (send_command(0x2A) != 0) return -1;
    buf4[0] = (x0 >> 8) & 0xFF;
    buf4[1] = x0 & 0xFF;
    buf4[2] = (x1 >> 8) & 0xFF;
    buf4[3] = x1 & 0xFF;
    if (send_data(buf4, 4) != 0) return -1;

    // Page Address Set (0x2B)
    if (send_command(0x2B) != 0) return -1;
    buf4[0] = (y0 >> 8) & 0xFF;
    buf4[1] = y0 & 0xFF;
    buf4[2] = (y1 >> 8) & 0xFF;
    buf4[3] = y1 & 0xFF;
    if (send_data(buf4, 4) != 0) return -1;

    return 0;
}

// ---- Start memory write (0x2C) ----
int start_memory_write(void)
{
    return send_command(0x2C);
}

// ---- Utility: pack 8-bit RGB into RGB565 (high byte, low byte) ----
static inline void pack_rgb565(uint8_t r, uint8_t g, uint8_t b, uint8_t *hi, uint8_t *lo)
{
    uint16_t r5 = (r >> 3) & 0x1F;
    uint16_t g6 = (g >> 2) & 0x3F;
    uint16_t b5 = (b >> 3) & 0x1F;
    uint16_t pixel = (r5 << 11) | (g6 << 5) | b5;
    *hi = (pixel >> 8) & 0xFF;
    *lo = pixel & 0xFF;
}

// ---- Draw a small rectangle (useful for first test) ----
int draw_rect(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint8_t r, uint8_t g, uint8_t b)
{
    if (set_window(x0, y0, x1, y1) != 0) return -1;
    if (start_memory_write() != 0) return -1;

    uint32_t w = (uint32_t)(x1 - x0 + 1);
    uint32_t h = (uint32_t)(y1 - y0 + 1);
    uint32_t pixels = w * h;

    // Choose a modest buffer for streaming (e.g., 64 pixels)
    const uint32_t N = 64;
    uint8_t chunk[N * 2];
    uint8_t hi, lo;
    pack_rgb565(r, g, b, &hi, &lo);
    for (uint32_t i = 0; i < N; ++i) { chunk[2*i] = hi; chunk[2*i+1] = lo; }

    while (pixels > 0) {
        uint32_t to_send = (pixels >= N) ? N : pixels;
        int rc = send_data(chunk, to_send * 2);
        if (rc != 0) return -1;
        pixels -= to_send;
    }
    return 0;
}

// ---- Fill entire screen with a color using chunking (CHUNK_PIXELS) ----
int fill_screen(uint8_t r, uint8_t g, uint8_t b)
{
    if (set_window(0, 0, SCREEN_WIDTH - 1, SCREEN_HEIGHT - 1) != 0) return -1;
    if (start_memory_write() != 0) return -1;

    uint8_t chunk[CHUNK_BYTES];
    uint8_t hi, lo;
    pack_rgb565(r, g, b, &hi, &lo);
    for (uint32_t i = 0; i < CHUNK_PIXELS; ++i)
    {
        chunk[2*i] = hi;
        chunk[2*i + 1] = lo;
    }

    // send row by row
    for (uint32_t row = 0; row < SCREEN_HEIGHT; ++row)
    {
        for (uint32_t repeat = 0; repeat < (SCREEN_WIDTH / CHUNK_PIXELS); ++repeat)
        {
            if (send_data(chunk, CHUNK_BYTES) != 0) 
            {
                return -1;
            }
        }
    }

    return 0;
}
