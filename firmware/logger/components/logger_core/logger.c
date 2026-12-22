#include "logger.h"

#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "obd_decode.h"
#include "obd_request.h"

#define SESSION_MS          (10u * 60u * 1000u)
#define MAX_UNANSWERED      3
#define LISTEN_MS           5000
#define CHECK_MS            1000
/* The only message expected at the connector comes about twice per second. It
 * repeats without end when nobody acknowledges it. */
#define MAX_FRAMES_IN_CHECK 500
#define MAX_ERRORS_IN_CHECK 10
#define MAX_LISTED_IDS      48
#define LIVE_PERIOD_MS      1000
#define LIVE_ENGINE_OFF_MS  5000
#define KEY_POLL_MS         50
#define DID_VIN             0xF190
#define DID_VIN_OBD         0xF802 /* F8xx repeats the information types of service 09 */

#define MAX_ARGS            4

static void say(logger_t *logger, const char *format, ...)
{
    char text[256];
    va_list args;

    va_start(args, format);
    vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    logger->port->print(text);
}

/* ---- Modes and permission ---- */

static bool set_mode(logger_t *logger, can_mode_t mode)
{
    logger->unanswered = 0;
    if (!logger->port->set_mode(mode)) {
        logger->mode = CAN_MODE_OFF;
        say(logger, "FEHLER: Der CAN-Treiber startet nicht. Board neu starten (Taste RST).");
        return false;
    }
    logger->mode = mode;
    return true;
}

static void end_session(logger_t *logger, const char *reason)
{
    if (set_mode(logger, CAN_MODE_LISTEN)) {
        say(logger, "%s Der Logger hört jetzt nur noch zu.", reason);
    }
}

/* Ends an expired permission. Returns true while sending is allowed. */
static bool session_is_active(logger_t *logger)
{
    if (logger->mode != CAN_MODE_NORMAL) {
        return false;
    }
    if (logger->port->is_bus_off()) {
        end_session(logger, "Zu viele Fehler auf dem CAN-Bus.");
        return false;
    }
    if (logger->port->now_ms() - logger->session_start_ms >= SESSION_MS) {
        end_session(logger, "Die 10 Minuten sind um.");
        return false;
    }
    return true;
}

static bool require_session(logger_t *logger)
{
    if (session_is_active(logger)) {
        return true;
    }
    say(logger, "Senden ist gesperrt. Zündung an? Dann zuerst: freigabe");
    return false;
}

/* Receives for a while and hands every frame to the callback. */
static void listen_for(logger_t *logger, uint32_t duration_ms,
                       void (*on_frame)(void *context, const can_frame_t *frame), void *context)
{
    const logger_port_t *port = logger->port;
    const uint32_t start = port->now_ms();
    uint32_t elapsed;
    can_frame_t frame;

    while ((elapsed = port->now_ms() - start) < duration_ms) {
        if (port->receive(&frame, duration_ms - elapsed) && on_frame != NULL) {
            on_frame(context, &frame);
        }
    }
}

/* ---- Asking and printing ---- */

/* The raw line keeps every answer usable later: time, number, ID, source, bytes. */
static void print_raw(logger_t *logger, uint32_t request_id, const uint8_t *request, uint8_t length)
{
    const obd_answer_t *answer = &logger->answer;
    char text[64 + 2 * ISOTP_RX_MAX];
    size_t used;

    logger->sequence++;
    used = (size_t)snprintf(text, sizeof(text), "R;%lu;%lu;%03lX;%02X",
                            (unsigned long)answer->time_ms, (unsigned long)logger->sequence,
                            (unsigned long)request_id, request[0]);
    for (uint8_t i = 1; i < length; i++) {
        used += (size_t)snprintf(&text[used], sizeof(text) - used, "%s%02X", i == 1 ? "-" : "", request[i]);
    }
    text[used++] = ';';
    for (uint16_t i = 0; i < answer->length; i++) {
        used += (size_t)snprintf(&text[used], sizeof(text) - used, "%02X", answer->payload[i]);
    }
    text[used] = '\0';
    logger->port->print(text);
}

static void explain_failure(logger_t *logger)
{
    const obd_answer_t *answer = &logger->answer;

    switch (answer->result) {
    case OBD_ANSWER_OK:
        break;
    case OBD_ANSWER_NEGATIVE:
        say(logger, "  Abgelehnt (%02X): %s.", answer->payload[2], obd_nrc_text(answer->payload[2]));
        break;
    case OBD_ANSWER_NONE:
        say(logger, "  Keine Antwort.");
        break;
    case OBD_ANSWER_BROKEN:
        say(logger, "  Antwort unvollständig oder unlesbar.");
        break;
    case OBD_ANSWER_NOT_SENT:
        say(logger, "  Niemand hat die Nachricht bestätigt. Zündung an? Kabel und CAN-H/CAN-L prüfen.");
        break;
    case OBD_ANSWER_REFUSED:
        say(logger, "  Gesperrt: Diese Anfrage steht nicht auf der Liste der Lesebefehle.");
        break;
    case OBD_ANSWER_BUS_ERROR:
        say(logger, "  Senden fehlgeschlagen (CAN-Fehler).");
        break;
    }
}

/* Asks once, prints the raw line and explains failures. May end the permission. */
static bool ask(logger_t *logger, uint32_t request_id, const uint8_t *request, uint8_t length)
{
    if (!require_session(logger)) {
        return false;
    }
    const obd_answer_result_t result =
        obd_client_ask(&logger->client, request_id, request, length, &logger->answer);

    if (logger->answer.length > 0) {
        print_raw(logger, request_id, request, length);
    }
    explain_failure(logger);

    if (result == OBD_ANSWER_BUS_ERROR) {
        end_session(logger, "CAN-Fehler beim Senden.");
    } else if (result == OBD_ANSWER_NONE || result == OBD_ANSWER_NOT_SENT) {
        logger->unanswered++;
        if (logger->unanswered >= MAX_UNANSWERED) {
            end_session(logger, "Dreimal hintereinander keine Antwort.");
        }
    } else {
        logger->unanswered = 0;
    }
    return result == OBD_ANSWER_OK;
}

static bool ask_pid(logger_t *logger, uint8_t pid)
{
    const uint8_t request[2] = {0x01, pid};
    return ask(logger, OBD_ID_ENGINE, request, sizeof(request));
}

/* Asks for one PID and converts it. */
static bool read_pid(logger_t *logger, uint8_t pid, int32_t *milli)
{
    return ask_pid(logger, pid) &&
           obd_decode_pid(pid, &logger->answer.payload[2], (size_t)logger->answer.length - 2, milli);
}

/* ---- Supported PIDs ---- */

static bool load_bitmaps(logger_t *logger)
{
    memset(logger->bitmaps, 0, sizeof(logger->bitmaps));
    logger->bitmaps_loaded = false;

    for (int i = 0; i < LOGGER_BITMAP_COUNT; i++) {
        const uint8_t base = (uint8_t)(i * 0x20);
        if (!ask_pid(logger, base) || logger->answer.length != 6) {
            return false;
        }
        memcpy(logger->bitmaps[i], &logger->answer.payload[2], 4);
        if (!obd_bitmap_has(base, logger->bitmaps[i], (uint8_t)(base + 0x20))) {
            break; /* no further range */
        }
    }
    logger->bitmaps_loaded = true;
    return true;
}

static bool pid_is_supported(const logger_t *logger, uint8_t pid)
{
    const int index = (pid - 1) / 0x20;
    return pid != 0 && index < LOGGER_BITMAP_COUNT &&
           obd_bitmap_has((uint8_t)(index * 0x20), logger->bitmaps[index], pid);
}

/* ---- Commands ---- */

static void command_help(logger_t *logger, int argc, char **argv);

static void command_status(logger_t *logger, int argc, char **argv)
{
    static const char *const mode_text[] = {
        [CAN_MODE_OFF] = "aus (CAN-Treiber läuft nicht)",
        [CAN_MODE_LISTEN] = "nur zuhören",
        [CAN_MODE_NORMAL] = "freigegeben",
        [CAN_MODE_SELF_TEST] = "Selbsttest",
    };
    const can_counters_t counters = logger->port->counters();
    (void)argc;
    (void)argv;

    say(logger, "Modus:          %s", mode_text[logger->mode]);
    if (logger->mode == CAN_MODE_NORMAL) {
        const uint32_t used = logger->port->now_ms() - logger->session_start_ms;
        const uint32_t left = used < SESSION_MS ? (SESSION_MS - used) / 1000 : 0;
        say(logger, "Freigabe:       noch %lu:%02lu min", (unsigned long)(left / 60), (unsigned long)(left % 60));
    }
    say(logger, "Läuft seit:     %lu s", (unsigned long)(logger->port->now_ms() / 1000));
    say(logger, "Empfangen:      %lu (verworfen: %lu)", (unsigned long)counters.received,
        (unsigned long)counters.dropped);
    say(logger, "Gesendet:       %lu (gesperrt: %lu)", (unsigned long)counters.sent,
        (unsigned long)counters.refused);
    say(logger, "CAN-Fehler:     %lu", (unsigned long)counters.bus_errors);
    logger->port->print_board_status();
}

typedef struct {
    struct {
        uint32_t id;
        bool extended;
        uint32_t count;
    } entries[MAX_LISTED_IDS];
    int used;
    uint32_t not_listed;
} id_list_t;

static void add_to_id_list(void *context, const can_frame_t *frame)
{
    id_list_t *list = context;

    for (int i = 0; i < list->used; i++) {
        if (list->entries[i].id == frame->id && list->entries[i].extended == frame->extended) {
            list->entries[i].count++;
            return;
        }
    }
    if (list->used == MAX_LISTED_IDS) {
        list->not_listed++;
        return;
    }
    list->entries[list->used].id = frame->id;
    list->entries[list->used].extended = frame->extended;
    list->entries[list->used].count = 1;
    list->used++;
}

static void command_listen(logger_t *logger, int argc, char **argv)
{
    id_list_t list = {0};
    (void)argc;
    (void)argv;

    if (logger->mode == CAN_MODE_NORMAL) {
        say(logger, "Die Freigabe endet damit.");
    }
    if (!set_mode(logger, CAN_MODE_LISTEN)) {
        return;
    }
    const can_counters_t before = logger->port->counters();
    say(logger, "Ich höre 5 Sekunden zu und sende nichts ...");
    listen_for(logger, LISTEN_MS, add_to_id_list, &list);
    const can_counters_t after = logger->port->counters();

    for (int i = 0; i < list.used; i++) {
        say(logger, list.entries[i].extended ? "  ID %08lX: %lu Nachrichten" : "  ID %03lX: %lu Nachrichten",
            (unsigned long)list.entries[i].id, (unsigned long)list.entries[i].count);
    }
    if (list.not_listed > 0) {
        say(logger, "  weitere IDs: %lu Nachrichten", (unsigned long)list.not_listed);
    }
    if (after.dropped != before.dropped) {
        say(logger, "  nicht mitgezählt: %lu (es kam mehr an, als ich verarbeiten kann)",
            (unsigned long)(after.dropped - before.dropped));
    }
    if (list.used == 0) {
        say(logger, "Nichts gehört. Im Auto mit Zündung an ist das ein Warnzeichen: Kontakte und Kabel prüfen.");
        say(logger, "Am Schreibtisch ist es normal, der Simulator sendet nur Antworten.");
    }
    if (after.bus_errors != before.bus_errors) {
        say(logger, "CAN-Fehler dabei: %lu", (unsigned long)(after.bus_errors - before.bus_errors));
    }
}

/* Counts messages for a second in the given mode. Returns false on bus errors. */
static bool check_bus(logger_t *logger, can_mode_t mode, uint32_t *heard)
{
    if (!set_mode(logger, mode)) {
        return false;
    }
    const can_counters_t before = logger->port->counters();
    listen_for(logger, CHECK_MS, NULL, NULL);
    const can_counters_t after = logger->port->counters();

    *heard = after.received - before.received;
    if (logger->port->is_bus_off() || after.bus_errors - before.bus_errors > MAX_ERRORS_IN_CHECK) {
        end_session(logger, "Der CAN-Bus meldet Fehler. Kabel prüfen.");
        return false;
    }
    return true;
}

static void command_release(logger_t *logger, int argc, char **argv)
{
    uint32_t heard_passive = 0;
    uint32_t heard_active;
    const bool was_released = logger->mode == CAN_MODE_NORMAL;
    (void)argc;
    (void)argv;

    logger->bitmaps_loaded = false;
    say(logger, "Einen Moment, ich prüfe den Bus ...");

    /* Listen first: with a wrong cable an active node would disturb the car. Not when
     * extending a permission: the gateway reports errors for a moment when our
     * acknowledge disappears, which would look like a wrong cable. A flood is normal
     * here, because nobody acknowledges yet. */
    if (!was_released && !check_bus(logger, CAN_MODE_LISTEN, &heard_passive)) {
        return;
    }
    logger->session_start_ms = logger->port->now_ms();
    if (!check_bus(logger, CAN_MODE_NORMAL, &heard_active)) {
        return;
    }
    if (heard_active > MAX_FRAMES_IN_CHECK) {
        end_session(logger, "Unerwartet viele Nachrichten auf dem Bus.");
        return;
    }
    say(logger, "Freigegeben für 10 Minuten. Nur Lesebefehle sind möglich. Beenden mit: stopp");
    if (heard_passive + heard_active == 0) {
        say(logger, "Achtung: Auf dem Bus ist es still. Am Schreibtisch normal, im Auto ein Zeichen für");
        say(logger, "Zündung aus oder schlechten Kontakt.");
    }
}

static void command_stop(logger_t *logger, int argc, char **argv)
{
    (void)argc;
    (void)argv;
    end_session(logger, "Gestoppt.");
}

static void count_frame(void *context, const can_frame_t *frame)
{
    (void)frame;
    (*(uint32_t *)context)++;
}

static bool self_test_echo_arrived(logger_t *logger, const can_frame_t *sent)
{
    const uint32_t start = logger->port->now_ms();
    uint32_t elapsed;
    can_frame_t frame;

    while ((elapsed = logger->port->now_ms() - start) < 200) {
        if (logger->port->receive(&frame, 200 - elapsed) && !frame.extended && frame.id == sent->id &&
            frame.dlc == sent->dlc && memcmp(frame.data, sent->data, sizeof(frame.data)) == 0) {
            return true;
        }
    }
    return false;
}

static void command_self_test(logger_t *logger, int argc, char **argv)
{
    const uint8_t request[2] = {0x01, 0x0C};
    can_frame_t frame;
    uint32_t heard = 0;

    if (argc != 2 || strcmp(argv[1], "ja") != 0) {
        say(logger, "Nur am Schreibtisch, NIE am Auto! Der Test schickt eine Nachricht durch das CAN-Modul");
        say(logger, "und prüft, ob sie zurückkommt. Kein Auto angeschlossen? Dann: selbsttest ja");
        return;
    }
    if (!set_mode(logger, CAN_MODE_LISTEN)) {
        return;
    }
    say(logger, "Ich prüfe zuerst, ob wirklich niemand am Bus hängt ...");
    const uint32_t errors_before = logger->port->counters().bus_errors;
    listen_for(logger, CHECK_MS, count_frame, &heard);
    if (heard > 0 || logger->port->counters().bus_errors != errors_before) {
        say(logger, "Abgebrochen: Auf dem Bus ist Betrieb. Es wurde nichts gesendet.");
        return;
    }

    if (!set_mode(logger, CAN_MODE_SELF_TEST)) {
        return;
    }
    obd_build_request(&frame, OBD_ID_ENGINE, request, sizeof(request));
    const can_send_result_t sent = logger->port->send(&frame);
    const bool passed = sent == CAN_SEND_OK && self_test_echo_arrived(logger, &frame);
    if (!set_mode(logger, CAN_MODE_LISTEN)) {
        return;
    }
    if (passed) {
        say(logger, "Selbsttest bestanden: Die Nachricht ging durch das CAN-Modul und kam richtig zurück.");
    } else {
        say(logger, "Selbsttest NICHT bestanden: Die Nachricht kam nicht zurück.");
        say(logger, "Prüfen: 3V3 und GND am Modul, GPIO4 an CAN TX, GPIO5 an CAN RX, 120-Ohm-Abschluss.");
    }
}

static void command_pids(logger_t *logger, int argc, char **argv)
{
    int count = 0;
    (void)argc;
    (void)argv;

    if (!load_bitmaps(logger)) {
        say(logger, "Die Liste ist nicht vollständig.");
        return;
    }
    say(logger, "Das Motorsteuergerät kennt diese PIDs:");
    for (int pid = 1; pid <= 0xC0; pid++) {
        if (pid % 0x20 == 0 || !pid_is_supported(logger, (uint8_t)pid)) {
            continue; /* every 32nd PID is only the next list */
        }
        const obd_pid_info_t *info = obd_pid_info((uint8_t)pid);
        say(logger, "  %02X  %s", pid, info != NULL ? info->name : "(hier ohne Umrechnung)");
        count++;
    }
    say(logger, "Zusammen %d.", count);
}

static void print_value(logger_t *logger, uint8_t pid)
{
    const obd_pid_info_t *info = obd_pid_info(pid);
    int32_t milli;
    char value[24];

    if (info == NULL) {
        if (ask_pid(logger, pid)) {
            say(logger, "  PID %02X: noch keine Umrechnung hinterlegt, die Rohdaten stehen oben.", pid);
        }
    } else if (read_pid(logger, pid, &milli)) {
        obd_format_milli(milli, info->decimals, value, sizeof(value));
        say(logger, "  %s: %s %s", info->name, value, info->unit);
    } else if (logger->answer.result == OBD_ANSWER_OK && logger->answer.length > 0) {
        say(logger, "  %s: Antwort hat eine unerwartete Länge.", info->name);
    }
}

/* Reads up to max_digits hex digits and nothing else. */
static bool parse_hex(const char *text, size_t max_digits, uint32_t *value)
{
    const size_t length = strlen(text);

    if (length == 0 || length > max_digits || strspn(text, "0123456789abcdefABCDEF") != length) {
        return false;
    }
    *value = (uint32_t)strtoul(text, NULL, 16);
    return true;
}

static void command_value(logger_t *logger, int argc, char **argv)
{
    uint32_t pid;

    if (argc != 2 || !parse_hex(argv[1], 2, &pid)) {
        say(logger, "So geht es: wert 0C   (PID mit zwei Zeichen, 0C ist die Drehzahl)");
        return;
    }
    if (require_session(logger)) {
        print_value(logger, (uint8_t)pid);
    }
}

static void command_values(logger_t *logger, int argc, char **argv)
{
    (void)argc;
    (void)argv;

    if (!logger->bitmaps_loaded && !load_bitmaps(logger)) {
        return;
    }
    for (size_t i = 0; i < OBD_PID_COUNT; i++) {
        if (!pid_is_supported(logger, OBD_PIDS[i].pid)) {
            say(logger, "  %s: gibt dieses Auto nicht aus.", OBD_PIDS[i].name);
            continue;
        }
        if (!require_session(logger)) {
            return;
        }
        print_value(logger, OBD_PIDS[i].pid);
        if (logger->mode != CAN_MODE_NORMAL) {
            return;
        }
    }
}

/* Waits for the rest of the second. Returns a typed line at once, otherwise NULL. */
static const char *wait_for_line(logger_t *logger, uint32_t start_ms, uint32_t duration_ms)
{
    const char *line;

    while ((line = logger->port->poll_line()) == NULL && logger->port->now_ms() - start_ms < duration_ms) {
        listen_for(logger, KEY_POLL_MS, NULL, NULL);
    }
    return line;
}

static void command_live(logger_t *logger, int argc, char **argv)
{
    static const uint8_t pids[] = {0x0C, 0x0D, 0x05, 0x42};
    uint32_t engine_seen_ms;
    (void)argc;
    (void)argv;

    if (!logger->bitmaps_loaded && !load_bitmaps(logger)) {
        return;
    }
    say(logger, "Jede Sekunde ein Satz Werte. Beenden mit Enter oder einem neuen Befehl.");
    engine_seen_ms = logger->port->now_ms();
    for (;;) {
        const uint32_t round_start_ms = logger->port->now_ms();
        char text[160] = "  ";
        size_t used = 2;

        for (size_t i = 0; i < sizeof(pids); i++) {
            const obd_pid_info_t *info = obd_pid_info(pids[i]);
            char value[24] = "?";
            int32_t milli;

            if (!pid_is_supported(logger, pids[i])) {
                continue;
            }
            if (read_pid(logger, pids[i], &milli)) {
                obd_format_milli(milli, info->decimals, value, sizeof(value));
                if (pids[i] == 0x0C && milli > 0) {
                    engine_seen_ms = logger->port->now_ms();
                }
            }
            if (logger->mode != CAN_MODE_NORMAL) {
                return; /* the reason was already printed */
            }
            used += (size_t)snprintf(&text[used], sizeof(text) - used, "%s%s %s",
                                     used > 2 ? " | " : "", value, info->unit);
        }
        say(logger, "%s", text);

        if (logger->port->now_ms() - engine_seen_ms >= LIVE_ENGINE_OFF_MS) {
            /* Not asking is not enough: in normal mode we would go on acknowledging. */
            end_session(logger, "Der Motor läuft nicht (keine Drehzahl).");
            return;
        }
        logger->next_line = wait_for_line(logger, round_start_ms, LIVE_PERIOD_MS);
        if (logger->next_line != NULL) {
            say(logger, "Live-Anzeige beendet.%s", logger->next_line[0] == '\0'
                ? " Die Freigabe läuft weiter, beenden mit: stopp" : "");
            return;
        }
    }
}

static void read_fault_codes(logger_t *logger, uint8_t service, const char *title)
{
    const uint8_t request[1] = {service};
    const obd_answer_t *answer = &logger->answer;

    if (!ask(logger, OBD_ID_ENGINE, request, sizeof(request))) {
        return;
    }
    /* Service, number of codes, then two bytes per code. */
    if (answer->length < 2 || answer->length != 2 + 2 * answer->payload[1]) {
        say(logger, "  %s: Antwort hat eine unerwartete Länge.", title);
        return;
    }
    if (answer->payload[1] == 0) {
        say(logger, "  %s: keine", title);
        return;
    }
    for (uint8_t i = 0; i < answer->payload[1]; i++) {
        char code[6];
        obd_format_dtc(&answer->payload[2 + 2 * i], code);
        say(logger, "  %s: %s", title, code);
    }
}

static void command_faults(logger_t *logger, int argc, char **argv)
{
    (void)argc;
    (void)argv;

    read_fault_codes(logger, 0x03, "Gespeicherte Fehler");
    if (logger->mode == CAN_MODE_NORMAL) {
        read_fault_codes(logger, 0x07, "Fehler auf Verdacht");
    }
}

static void print_did(logger_t *logger, uint32_t did)
{
    const uint8_t *data = &logger->answer.payload[3];
    const size_t length = (size_t)logger->answer.length - 3;
    char text[ISOTP_RX_MAX + 1];
    unsigned long number = 0;

    for (size_t i = 0; i < length; i++) {
        if (data[i] < 0x20 || data[i] > 0x7E) {
            /* not a text: small values are also shown as a number */
            for (size_t k = 0; k < length && length <= 4; k++) {
                number = (number << 8) | data[k];
            }
            if (length <= 4) {
                say(logger, "  DID %04lX: Zahl %lu (noch ohne Umrechnung)", (unsigned long)did, number);
            } else {
                say(logger, "  DID %04lX: %u Bytes (noch ohne Umrechnung)", (unsigned long)did, (unsigned)length);
            }
            return;
        }
        text[i] = (char)data[i];
    }
    text[length] = '\0';
    say(logger, "  DID %04lX: Text \"%s\"", (unsigned long)did, text);
}

static void command_did(logger_t *logger, int argc, char **argv)
{
    uint32_t id;
    uint32_t did;

    if (argc != 3 || !parse_hex(argv[1], 3, &id) || !parse_hex(argv[2], 4, &did)) {
        say(logger, "So geht es: did 7E0 202F   (Steuergerät, dann die Kennung des Werts)");
        return;
    }
    if (id != OBD_ID_ENGINE && id != OBD_ID_GATEWAY && id != OBD_ID_CLUSTER) {
        say(logger, "Erlaubt sind 7E0 (Motor), 710 (Gateway) und 714 (Tacho).");
        return;
    }
    if (did == DID_VIN || did == DID_VIN_OBD) {
        /* The output is meant to be saved and shared, the VIN identifies the owner. */
        say(logger, "%04lX ist die Fahrgestellnummer. Sie wird absichtlich nicht gelesen.", (unsigned long)did);
        return;
    }
    const uint8_t request[3] = {0x22, (uint8_t)(did >> 8), (uint8_t)did};
    if (ask(logger, id, request, sizeof(request))) {
        print_did(logger, did);
    }
}

typedef struct {
    const char *name;
    void (*run)(logger_t *logger, int argc, char **argv);
    const char *help;  /* NULL: hidden second spelling */
} command_t;

static const command_t s_commands[] = {
    {"hilfe", command_help, "hilfe            diese Übersicht"},
    {"status", command_status, "status           Modus, Zähler, Zustand des Boards"},
    {"hoeren", command_listen, "hoeren           5 Sekunden nur zuhören, sendet nichts"},
    {"hören", command_listen, NULL},
    {"freigabe", command_release, "freigabe         Zündung ist an: Lesen für 10 Minuten erlauben"},
    {"stopp", command_stop, "stopp            Freigabe beenden, nur noch zuhören"},
    {"pids", command_pids, "pids             welche Werte das Auto kennt"},
    {"wert", command_value, "wert 0C          einen Wert lesen (0C = Drehzahl)"},
    {"werte", command_values, "werte            alle bekannten Werte einmal"},
    {"live", command_live, "live             jede Sekunde Werte, solange der Motor läuft"},
    {"fehler", command_faults, "fehler           Fehlercodes lesen (löschen ist nicht möglich)"},
    {"did", command_did, "did 7E0 202F     VW-eigenen Wert lesen"},
    {"selbsttest", command_self_test, "selbsttest       CAN-Modul prüfen, NUR ohne Auto"},
};
#define COMMAND_COUNT (sizeof(s_commands) / sizeof(s_commands[0]))

static void command_help(logger_t *logger, int argc, char **argv)
{
    (void)argc;
    (void)argv;
    for (size_t i = 0; i < COMMAND_COUNT; i++) {
        if (s_commands[i].help != NULL) {
            say(logger, "  %s", s_commands[i].help);
        }
    }
}

/* ---- Interface ---- */

void logger_init(logger_t *logger, const logger_port_t *port)
{
    memset(logger, 0, sizeof(*logger));
    logger->port = port;
    logger->client.port = port;
    say(logger, "Golf-Logger. Übersicht mit: hilfe");
    if (set_mode(logger, CAN_MODE_LISTEN)) {
        say(logger, "Der Logger hört nur zu und sendet nichts.");
    }
}

static void run_line(logger_t *logger, const char *line)
{
    char buffer[96];
    char *argv[MAX_ARGS];
    int argc = 0;
    size_t length = 0;
    bool in_word = false;

    /* Split into lower case words. */
    for (; line[length] != '\0' && length < sizeof(buffer) - 1; length++) {
        const unsigned char c = (unsigned char)line[length];
        buffer[length] = isspace(c) ? '\0' : (char)(c < 0x80 ? tolower(c) : c);
        if (buffer[length] == '\0') {
            in_word = false;
        } else if (!in_word) {
            in_word = true;
            if (argc == MAX_ARGS) {
                say(logger, "Zu viele Angaben. Übersicht mit: hilfe");
                return;
            }
            argv[argc++] = &buffer[length];
        }
    }
    buffer[length] = '\0';

    if (argc == 0) {
        return;
    }
    for (size_t i = 0; i < COMMAND_COUNT; i++) {
        if (strcmp(argv[0], s_commands[i].name) == 0) {
            s_commands[i].run(logger, argc, argv);
            return;
        }
    }
    say(logger, "Den Befehl \"%s\" gibt es nicht. Übersicht mit: hilfe", argv[0]);
}

void logger_handle_line(logger_t *logger, const char *line)
{
    while (line != NULL) {
        logger->next_line = NULL;
        run_line(logger, line);
        line = logger->next_line;
    }
}

void logger_tick(logger_t *logger)
{
    can_frame_t frame;

    /* Nobody reads the bus between commands, so keep the queue empty. */
    for (int i = 0; i < 256 && logger->port->receive(&frame, 0); i++) {
    }
    session_is_active(logger);
}
