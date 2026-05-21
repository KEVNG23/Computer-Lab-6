/* RingBuffer stream-port configuration for Percepio View snapshot traces. */
#ifndef TRC_STREAM_PORT_CONFIG_H
#define TRC_STREAM_PORT_CONFIG_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define TRC_STREAM_PORT_RINGBUFFER_MODE_STOP_WHEN_FULL       ( 0U )
#define TRC_STREAM_PORT_RINGBUFFER_MODE_OVERWRITE_WHEN_FULL  ( 1U )

/* 16 KiB is enough for several demo passes while still being modest on the
 * TM4C1294's 256 KiB SRAM.  Increase to 32768 if students want a longer trace. */
#define TRC_CFG_STREAM_PORT_BUFFER_SIZE              16384U
#define TRC_CFG_STREAM_PORT_RINGBUFFER_MODE          TRC_STREAM_PORT_RINGBUFFER_MODE_OVERWRITE_WHEN_FULL

#ifdef __cplusplus
}
#endif

#endif /* TRC_STREAM_PORT_CONFIG_H */
