#include "obd_client.h"

#include <string.h>

#include "obd_request.h"

#define REQUEST_GAP_MS      100   /* at most 10 requests per second */
#define ANSWER_TIMEOUT_MS   200   /* the control unit has 50 ms, plus reserve */
#define PENDING_TIMEOUT_MS  5000  /* after "answer comes later" (0x78) */
#define NEXT_PART_MS        1000  /* between two parts of a long answer */
#define TOTAL_TIMEOUT_MS    15000
#define SEND_RETRIES        2
#define RETRY_PAUSE_MS      20
#define MAX_STALE_FRAMES    256

#define NEGATIVE_RESPONSE   0x7F
#define NRC_PENDING         0x78

/* Waits and throws away everything that arrives meanwhile. */
static void discard_for(const logger_port_t *port, uint32_t duration_ms)
{
    const uint32_t start = port->now_ms();
    can_frame_t frame;
    uint32_t elapsed;

    while ((elapsed = port->now_ms() - start) < duration_ms) {
        port->receive(&frame, duration_ms - elapsed);
    }
}

static void prepare_bus(obd_client_t *client)
{
    const logger_port_t *port = client->port;
    can_frame_t frame;

    if (client->has_asked) {
        const uint32_t since_last = port->now_ms() - client->last_request_ms;
        if (since_last < REQUEST_GAP_MS) {
            discard_for(port, REQUEST_GAP_MS - since_last);
        }
    }
    for (int i = 0; i < MAX_STALE_FRAMES && port->receive(&frame, 0); i++) {
    }
}

static can_send_result_t send_with_retry(const logger_port_t *port, const can_frame_t *frame)
{
    can_send_result_t result = port->send(frame);

    for (int retry = 0; result == CAN_SEND_NO_ACK && retry < SEND_RETRIES; retry++) {
        discard_for(port, RETRY_PAUSE_MS);
        result = port->send(frame);
    }
    return result;
}

static obd_answer_result_t result_of_failed_send(can_send_result_t result)
{
    switch (result) {
    case CAN_SEND_NO_ACK:
        return OBD_ANSWER_NOT_SENT;
    case CAN_SEND_REFUSED:
        return OBD_ANSWER_REFUSED;
    default:
        return OBD_ANSWER_BUS_ERROR;
    }
}

/* Number of bytes after the service that the control unit repeats in its answer. */
static uint8_t echo_length(uint8_t service)
{
    switch (service) {
    case 0x01: /* PID */
    case 0x09: /* information type */
    case 0x19: /* subfunction */
        return 1;
    case 0x02: /* PID and frame number */
    case 0x22: /* data identifier */
        return 2;
    default:
        return 0;
    }
}

/* Is this the answer to our question, and not to an earlier one? */
static bool answers_request(const uint8_t *payload, uint16_t length, const uint8_t *request)
{
    const uint8_t echo = echo_length(request[0]);

    return length >= 1 + echo && payload[0] == (request[0] | 0x40) &&
           memcmp(&payload[1], &request[1], echo) == 0;
}

static obd_answer_result_t wait_for_answer(obd_client_t *client, uint32_t request_id,
                                           const uint8_t *request, obd_answer_t *answer)
{
    const logger_port_t *port = client->port;
    const uint32_t response_id = obd_response_id(request_id);
    const uint32_t start = port->now_ms();
    uint32_t wait_start = start;
    uint32_t wait_ms = ANSWER_TIMEOUT_MS;
    isotp_rx_t *rx = &client->rx;
    bool flow_control_sent = false;

    isotp_rx_reset(rx);
    for (;;) {
        const uint32_t now = port->now_ms();
        const uint32_t elapsed = now - wait_start;
        can_frame_t frame;

        if (elapsed >= wait_ms || now - start >= TOTAL_TIMEOUT_MS) {
            return rx->active ? OBD_ANSWER_BROKEN : OBD_ANSWER_NONE;
        }
        if (!port->receive(&frame, wait_ms - elapsed) || frame.extended || frame.id != response_id) {
            continue;
        }

        switch (isotp_rx_feed(rx, &frame)) {
        case ISOTP_RX_IGNORED:
            break;

        case ISOTP_RX_SEND_FLOW_CONTROL: {
            can_frame_t flow_control;
            if (!answers_request(rx->payload, rx->received, request)) {
                isotp_rx_reset(rx); /* meant for another tester */
                break;
            }
            if (flow_control_sent) {
                return OBD_ANSWER_BROKEN; /* started again: never send more than one */
            }
            flow_control_sent = true;
            obd_build_flow_control(&flow_control, request_id);
            const can_send_result_t sent = send_with_retry(port, &flow_control);
            if (sent != CAN_SEND_OK) {
                return result_of_failed_send(sent);
            }
            wait_start = port->now_ms();
            wait_ms = NEXT_PART_MS;
            break;
        }

        case ISOTP_RX_IN_PROGRESS:
            wait_start = port->now_ms();
            wait_ms = NEXT_PART_MS;
            break;

        case ISOTP_RX_COMPLETE: {
            const bool negative = rx->length == 3 && rx->payload[0] == NEGATIVE_RESPONSE &&
                                  rx->payload[1] == request[0];
            if (negative && rx->payload[2] == NRC_PENDING) {
                wait_start = port->now_ms();
                wait_ms = PENDING_TIMEOUT_MS;
                break;
            }
            if (!negative && !answers_request(rx->payload, rx->length, request)) {
                break; /* late answer to an earlier question */
            }
            answer->time_ms = port->now_ms();
            answer->length = rx->length;
            memcpy(answer->payload, rx->payload, rx->length);
            return negative ? OBD_ANSWER_NEGATIVE : OBD_ANSWER_OK;
        }

        case ISOTP_RX_ERROR_SEQUENCE:
        case ISOTP_RX_ERROR_TOO_LONG:
        case ISOTP_RX_ERROR_FORMAT:
            return OBD_ANSWER_BROKEN;
        }
    }
}

obd_answer_result_t obd_client_ask(obd_client_t *client, uint32_t request_id,
                                   const uint8_t *request, uint8_t length, obd_answer_t *answer)
{
    can_frame_t frame;

    answer->length = 0;
    answer->time_ms = 0;
    if (!obd_build_request(&frame, request_id, request, length)) {
        answer->result = OBD_ANSWER_REFUSED;
        return answer->result;
    }
    prepare_bus(client);
    client->has_asked = true;
    const can_send_result_t sent = send_with_retry(client->port, &frame);
    client->last_request_ms = client->port->now_ms();
    answer->result = sent == CAN_SEND_OK ? wait_for_answer(client, request_id, request, answer)
                                         : result_of_failed_send(sent);
    return answer->result;
}
