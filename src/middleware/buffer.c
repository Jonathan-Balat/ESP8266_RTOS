#include <string.h>
#include "middleware/buffer.h"

#define BUFFER_SIZE (0x800)


/********** STATIC VARIABLE **********/
static uint8_t dataBuff[BUFFER_SIZE];
static bool isLocked;

/********** BUFFER MANAGEMENT **********/
void init_buffer(void)
{
    memset(dataBuff, 0, BUFFER_SIZE);
    isLocked = false;
}

/********** BUFFER APIS **********/
bool is_buffer_available(void)
{
    return !isLocked;
}

bool get_buffer_semaphore(void)
{
    // If locked, cannot acquire the semaphore.
    if (isLocked)
    {
        return false; 
    }

    isLocked = true;
    return true;
}

bool release_buffer_semaphore(void)
{
    // Semaphore is not acquired, cannot release
    if (!isLocked)
    {
        return false; 
    }

    isLocked = false;
    return true;
}

uint8_t *get_data_buffer(void)
{
    return dataBuff;
}