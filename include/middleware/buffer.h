#ifndef __BUFFER_H__
#define __BUFFER_H__

#include "esp_common.h"


/* Function Declarations */
extern void init_buffer(void);
extern bool get_buffer_semaphore(void);
extern bool release_buffer_semaphore(void);
extern bool is_buffer_available(void);
extern uint8_t *get_data_buffer(void);

#endif /* __BUFFER_H__ */