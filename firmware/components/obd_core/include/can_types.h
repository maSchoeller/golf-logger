#pragma once

#include <stdbool.h>
#include <stdint.h>

/** One classic CAN frame. */
typedef struct {
    uint32_t id;
    bool extended;   /**< true: 29-bit ID, false: 11-bit ID */
    bool remote;     /**< true: remote request (RTR), never used by OBD */
    uint8_t dlc;     /**< number of data bytes, 0 to 8 */
    uint8_t data[8];
} can_frame_t;

typedef enum {
    CAN_MODE_OFF,        /**< no driver running */
    CAN_MODE_LISTEN,     /**< receive only, not even acknowledge bits */
    CAN_MODE_NORMAL,     /**< may send, acknowledges frames of others */
    CAN_MODE_SELF_TEST,  /**< sends to itself, never use this in the car */
} can_mode_t;

typedef enum {
    CAN_SEND_OK,
    CAN_SEND_NO_ACK,   /**< frame went out, but nobody acknowledged it */
    CAN_SEND_REFUSED,  /**< blocked by the allow-list or by the current mode */
    CAN_SEND_BUS_OFF,  /**< controller switched itself off after many errors */
    CAN_SEND_ERROR,    /**< driver problem */
} can_send_result_t;

/** Counted since the program started. */
typedef struct {
    uint32_t received;
    uint32_t dropped;     /**< received, but the queue was full */
    uint32_t bus_errors;
    uint32_t sent;        /**< acknowledged by another node */
    uint32_t refused;     /**< blocked by the allow-list or by the current mode */
} can_counters_t;
