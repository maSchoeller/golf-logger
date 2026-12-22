#pragma once

#include "isotp_rx.h"
#include "logger_port.h"

typedef enum {
    OBD_ANSWER_OK,
    OBD_ANSWER_NEGATIVE,   /**< the control unit answered, but refused */
    OBD_ANSWER_NONE,       /**< request went out, nobody answered in time */
    OBD_ANSWER_BROKEN,     /**< parts missing, too long or malformed */
    OBD_ANSWER_NOT_SENT,   /**< nobody on the bus acknowledged the request */
    OBD_ANSWER_REFUSED,    /**< blocked by the read-only rule */
    OBD_ANSWER_BUS_ERROR,  /**< bus-off or driver problem */
} obd_answer_result_t;

typedef struct {
    obd_answer_result_t result;
    uint32_t time_ms;               /**< when the answer was complete */
    uint16_t length;                /**< 0 without an answer */
    uint8_t payload[ISOTP_RX_MAX];  /**< starts with the service byte */
} obd_answer_t;

/** Asks one question at a time and waits for its answer. */
typedef struct {
    const logger_port_t *port;
    bool has_asked;
    uint32_t last_request_ms;
    isotp_rx_t rx;
} obd_client_t;

/**
 * Sends one request (service byte first) and waits for the answer. Keeps at
 * least 100 ms between two requests.
 */
obd_answer_result_t obd_client_ask(obd_client_t *client, uint32_t request_id,
                                   const uint8_t *request, uint8_t length, obd_answer_t *answer);
