/* The complete console of the logger against the simulator, through a bus in memory. */

#include <stdlib.h>

#include "check.h"
#include "fake_bus.h"
#include "tx_allow_list.h"

static logger_t s_logger;

static void start(void)
{
    fake_bus_reset();
    logger_init(&s_logger, &g_fake_port);
}

static void clear_output(void)
{
    g_bus.output_length = 0;
    g_bus.output[0] = '\0';
}

/* Runs one command and returns only its own output. */
static const char *run(const char *line)
{
    clear_output();
    logger_handle_line(&s_logger, line);
    return g_bus.output;
}

static bool has(const char *text)
{
    return strstr(g_bus.output, text) != NULL;
}

static int count(const char *text)
{
    int found = 0;
    for (const char *p = g_bus.output; (p = strstr(p, text)) != NULL; p += strlen(text)) {
        found++;
    }
    return found;
}

static void type_later(const char *line, uint32_t delay_ms)
{
    g_bus.typed_line = line;
    g_bus.line_at_ms = g_bus.now_ms + delay_ms;
}

static void start_released(void)
{
    start();
    run("freigabe");
    CHECK(has("Freigegeben für 10 Minuten"));
    CHECK(g_bus.mode == CAN_MODE_NORMAL);
}

/* ---- Nothing is sent without permission ---- */

static void test_silent_by_default(void)
{
    static const char *const commands[] = {
        "", "hilfe", "status", "hoeren", "hören", "stopp", "pids", "wert 0C", "werte", "live",
        "fehler", "did 7E0 202F", "selbsttest", "selbsttest nein", "löschen", "freigabee",
    };

    start();
    CHECK(g_bus.mode == CAN_MODE_LISTEN);
    for (size_t i = 0; i < sizeof(commands) / sizeof(commands[0]); i++) {
        run(commands[i]);
        CHECK(g_bus.mode == CAN_MODE_LISTEN);
    }
    fake_bus_idle(&s_logger, 60 * 60 * 1000);
    CHECK(g_bus.sent_count == 0);
    CHECK(g_bus.counters.refused == 0); /* it did not even try */

    run("wert 0C");
    CHECK(has("Senden ist gesperrt"));

    /* the permission alone does not send anything either */
    run("freigabe");
    fake_bus_idle(&s_logger, 60 * 1000);
    CHECK(g_bus.sent_count == 0);
}

/* ---- Reading values ---- */

static void test_values(void)
{
    start_released();
    run("werte");
    CHECK(count("R;") == 3 + 7); /* three support lists, seven values */
    CHECK(has(";7E0;01-00;4100"));
    CHECK(has("Drehzahl: "));
    CHECK(has("Kühlmitteltemperatur: 20 °C") || has("Kühlmitteltemperatur: 21 °C"));
    CHECK(has("Spannung am Steuergerät: 14,10 V"));
    CHECK(has("Tankfüllstand: 62,0 %"));

    run("werte"); /* the support lists are remembered */
    CHECK(count("R;") == 7);

    run("WERT 0c");
    CHECK(count("R;") == 1 && has(";01-0C;410C") && has("U/min"));
    run("wert 5C");
    CHECK(has(";01-5C;7F0112") && has("Abgelehnt (12)"));
    CHECK(run("wert") && has("So geht es"));
    CHECK(run("wert 123") && has("So geht es"));
    CHECK(run("wert 0x") && has("So geht es"));
    CHECK(run("wert -1") && has("So geht es"));
}

static void test_raw_line(void)
{
    unsigned long time_1;
    unsigned long time_2;
    unsigned long number_1;
    unsigned long number_2;

    start_released();
    ecu_sim_set_engine(&g_bus.ecu, false, g_bus.now_ms);
    run("wert 0C");
    CHECK(sscanf(g_bus.output, "R;%lu;%lu;", &time_1, &number_1) == 2);
    CHECK(has(";7E0;01-0C;410C0000\n"));
    run("wert 0C");
    CHECK(sscanf(g_bus.output, "R;%lu;%lu;", &time_2, &number_2) == 2);
    CHECK(number_2 == number_1 + 1);
    CHECK(time_2 >= time_1 + 100); /* never faster than ten per second */
}

static void test_pids(void)
{
    start_released();
    run("pids");
    CHECK(count("R;") == 3); /* 00, 20 and 40; the 40 list announces nothing further */
    CHECK(has("  0C  Drehzahl") && has("  42  Spannung am Steuergerät") && has("Zusammen 7."));
}

static void test_fault_codes(void)
{
    start_released();
    run("fehler");
    CHECK(has(";7E0;03;43011234\n") && has("Gespeicherte Fehler: P1234"));
    CHECK(has(";7E0;07;4700\n") && has("Fehler auf Verdacht: keine"));
}

static void test_did(void)
{
    start_released();
    run("did 7e0 202f");
    CHECK(has(";7E0;22-202F;62202F0E2F") && has("Zahl 3631"));
    run("did 7E0 1234");
    CHECK(has("Abgelehnt (31)"));

    /* long answer with "comes later" before and flow control in between */
    g_bus.sent_count = 0;
    run("did 7E0 F187");
    CHECK(has("Text \"SIMULATOR-TEILENUMMER\""));
    CHECK(g_bus.sent_count == 2 && g_bus.sent[1].frame.data[0] == 0x30);

    /* the VIN and foreign control units are not even asked */
    g_bus.sent_count = 0;
    CHECK(run("did 7E0 F190") && has("Fahrgestellnummer"));
    CHECK(run("did 7E0 F802") && has("Fahrgestellnummer"));
    CHECK(run("did 7DF 202F") && has("Erlaubt sind"));
    CHECK(run("did 7E1 202F") && has("Erlaubt sind"));
    CHECK(run("did 7E0") && has("So geht es"));
    CHECK(run("did 7E0 202F 00 00") && has("Zu viele Angaben"));
    CHECK(g_bus.sent_count == 0);
}

/* ---- The client itself ---- */

static void test_client(void)
{
    static const uint8_t vin_request[2] = {0x09, 0x02};
    static const uint8_t clear_codes[1] = {0x04};
    static const uint8_t rpm[2] = {0x01, 0x0C};
    static const uint8_t old_answer[8] = {0x03, 0x41, 0x05, 0x50};
    static const uint8_t foreign_long_answer[8] = {0x10, 0x14, 0x49, 0x02, 0x01};
    obd_client_t client = {.port = &g_fake_port};
    obd_answer_t answer;

    /* long answer to a question to everybody, flow control goes to the engine only */
    start_released();
    CHECK(obd_client_ask(&client, 0x7DF, vin_request, 2, &answer) == OBD_ANSWER_OK);
    CHECK(answer.length == 20 && memcmp(&answer.payload[3], "TESTVIN0000000000", 17) == 0);
    CHECK(g_bus.sent[0].frame.id == 0x7DF && g_bus.sent[1].frame.id == 0x7E0);

    /* a part of the answer gets lost */
    g_bus.lose_part = 1;
    CHECK(obd_client_ask(&client, 0x7E0, vin_request, 2, &answer) == OBD_ANSWER_BROKEN);
    g_bus.lose_part = 2;
    CHECK(obd_client_ask(&client, 0x7E0, vin_request, 2, &answer) == OBD_ANSWER_BROKEN);
    CHECK(answer.length == 0);
    g_bus.lose_part = 0;
    CHECK(obd_client_ask(&client, 0x7E0, rpm, 2, &answer) == OBD_ANSWER_OK);

    /* writing is refused before anything reaches the bus */
    g_bus.sent_count = 0;
    CHECK(obd_client_ask(&client, 0x7E0, clear_codes, 1, &answer) == OBD_ANSWER_REFUSED);
    CHECK(g_bus.sent_count == 0);

    /* late answers to earlier questions are not mixed up */
    g_bus.ecu.muted = true;
    const uint32_t before = g_bus.now_ms;
    CHECK(obd_client_ask(&client, 0x7E0, rpm, 2, &answer) == OBD_ANSWER_NONE);
    CHECK(g_bus.now_ms - before < 400);
    g_bus.ecu.muted = false;
    fake_bus_inject(0x7E8, false, old_answer);
    CHECK(obd_client_ask(&client, 0x7E0, rpm, 2, &answer) == OBD_ANSWER_OK);
    CHECK(answer.payload[1] == 0x0C);

    /* a long answer nobody here asked for gets no flow control */
    g_bus.ecu.muted = true;
    g_bus.sent_count = 0;
    g_bus.noise_period_ms = 0;
    CHECK(obd_client_ask(&client, 0x7E0, rpm, 2, &answer) == OBD_ANSWER_NONE);
    fake_bus_inject(0x7E8, false, foreign_long_answer);
    CHECK(obd_client_ask(&client, 0x7E0, rpm, 2, &answer) == OBD_ANSWER_NONE);
    CHECK(g_bus.sent_count == 2);

    /* a broken unit that repeats its first part gets one flow control, not thousands */
    start_released();
    g_bus.only_first_frames = true;
    run("did 7E0 202F");
    CHECK(has("Antwort unvollständig"));
    CHECK(g_bus.sent_count == 2 && g_bus.sent[1].frame.data[0] == 0x30);
}

/* ---- Everything that ends the permission ---- */

static void test_session_expires(void)
{
    start_released();
    fake_bus_idle(&s_logger, 9 * 60 * 1000);
    CHECK(g_bus.mode == CAN_MODE_NORMAL);
    fake_bus_idle(&s_logger, 61 * 1000);
    CHECK(g_bus.mode == CAN_MODE_LISTEN && has("Die 10 Minuten sind um"));

    /* also in the middle of a running live display */
    start_released();
    run("live");
    CHECK(has("Die 10 Minuten sind um") && g_bus.mode == CAN_MODE_LISTEN);
    CHECK(g_bus.now_ms > 9 * 60 * 1000 && g_bus.now_ms < 11 * 60 * 1000);
    for (int i = 1; i < g_bus.sent_count; i++) {
        CHECK(g_bus.sent[i].time_ms - g_bus.sent[i - 1].time_ms >= 100);
    }
}

static void test_no_answers(void)
{
    /* the control unit receives, but stays silent */
    start_released();
    run("stopp");
    CHECK(has("Gestoppt") && g_bus.mode == CAN_MODE_LISTEN);
    run("freigabe");
    g_bus.ecu.muted = true;
    g_bus.sent_count = 0;
    run("wert 0C");
    run("wert 0C");
    CHECK(has("Keine Antwort") && g_bus.mode == CAN_MODE_NORMAL);
    run("wert 0C");
    CHECK(has("Dreimal hintereinander") && g_bus.mode == CAN_MODE_LISTEN);
    CHECK(g_bus.sent_count == 3);

    /* nobody is on the bus: one attempt and two repetitions per question */
    start_released();
    g_bus.ecu_connected = false;
    run("wert 0C");
    CHECK(has("Niemand hat die Nachricht bestätigt") && g_bus.sent_count == 3);
    run("wert 0C");
    run("wert 0C");
    CHECK(g_bus.mode == CAN_MODE_LISTEN && g_bus.sent_count == 9);

    /* one answer in between starts the count again */
    start_released();
    g_bus.ecu.muted = true;
    run("wert 0C");
    run("wert 0C");
    g_bus.ecu.muted = false;
    run("wert 0C");
    g_bus.ecu.muted = true;
    run("wert 0C");
    run("wert 0C");
    CHECK(g_bus.mode == CAN_MODE_NORMAL);
}

static void test_bus_problems(void)
{
    start_released();
    g_bus.bus_off = true;
    clear_output();
    fake_bus_idle(&s_logger, 10);
    CHECK(g_bus.mode == CAN_MODE_LISTEN && has("Zu viele Fehler"));

    /* a flood of messages that does not stop although we acknowledge it */
    start();
    g_bus.noise_period_ms = 1;
    g_bus.noise_per_period = 3;
    run("freigabe");
    CHECK(has("Unerwartet viele Nachrichten") && g_bus.mode == CAN_MODE_LISTEN);

    start();
    g_bus.errors_per_ms = 1;
    run("freigabe");
    CHECK(has("meldet Fehler") && g_bus.mode == CAN_MODE_LISTEN);
    CHECK(g_bus.normal_mode_ms == 0); /* a wrong cable must not disturb the car */

    /* normal traffic does not disturb */
    start();
    g_bus.noise_period_ms = 500;
    g_bus.noise_per_period = 1;
    run("freigabe");
    CHECK(g_bus.mode == CAN_MODE_NORMAL && !has("Achtung"));
    run("werte");
    CHECK(count("R;") == 10);

    /* a second "freigabe" does not mistake the end of our acknowledge for a bad cable */
    run("freigabe");
    CHECK(g_bus.mode == CAN_MODE_NORMAL && has("Freigegeben"));

    /* a flood without errors while only listening is how a healthy car looks */
    start();
    g_bus.noise_period_ms = 1;
    g_bus.noise_per_period = 3;
    g_bus.noise_needs_ack = true;
    run("freigabe");
    CHECK(g_bus.mode == CAN_MODE_NORMAL && has("Freigegeben") && !has("Achtung"));

    /* silence: allowed because of the desk, but with a warning */
    start();
    run("freigabe");
    CHECK(g_bus.mode == CAN_MODE_NORMAL && has("Achtung: Auf dem Bus ist es still"));

    start_released();
    g_bus.start_fails = true;
    run("stopp");
    CHECK(has("Der CAN-Treiber startet nicht"));
    run("wert 0C");
    CHECK(has("Senden ist gesperrt") && g_bus.sent_count == 0);
}

/* ---- Live display ---- */

static void test_live(void)
{
    start_released();
    g_bus.engine_off_at_ms = g_bus.now_ms + 10000;
    const uint32_t begin = g_bus.now_ms;
    run("live");
    CHECK(has("Der Motor läuft nicht"));
    CHECK(g_bus.now_ms - begin > 14000 && g_bus.now_ms - begin < 17000);
    CHECK(count(" U/min | ") >= 14);
    CHECK(g_bus.mode == CAN_MODE_LISTEN); /* not even acknowledging any more */
    g_bus.sent_count = 0;
    fake_bus_idle(&s_logger, 60 * 1000);
    CHECK(g_bus.sent_count == 0);

    start_released();
    type_later("", 3500);
    const uint32_t begin_2 = g_bus.now_ms;
    run("live");
    CHECK(has("Live-Anzeige beendet.") && has("Die Freigabe läuft weiter"));
    CHECK(g_bus.now_ms - begin_2 < 5000 && g_bus.mode == CAN_MODE_NORMAL);

    /* a command typed during the display is carried out, above all "stopp" */
    type_later("Stopp ", 3500);
    run("live");
    CHECK(has("Gestoppt") && g_bus.mode == CAN_MODE_LISTEN);
    run("freigabe");
    type_later("live", 3500);
    g_bus.engine_off_at_ms = g_bus.now_ms + 10000;
    run("live");
    CHECK(count("Jede Sekunde ein Satz Werte") == 2 && has("Der Motor läuft nicht"));

    /* the car falls silent */
    start_released();
    run("pids");
    g_bus.ecu.muted = true;
    run("live");
    CHECK(has("Dreimal hintereinander") && g_bus.mode == CAN_MODE_LISTEN);
}

/* ---- Listening and self test ---- */

static void test_listen(void)
{
    start();
    run("hoeren");
    CHECK(has("Nichts gehört"));
    g_bus.noise_period_ms = 500;
    g_bus.noise_per_period = 1;
    run("hören");
    CHECK(has("ID 17F00010: 10 Nachrichten"));

    run("freigabe");
    run("hoeren");
    CHECK(has("Die Freigabe endet damit") && g_bus.mode == CAN_MODE_LISTEN);
    CHECK(g_bus.sent_count == 0);
}

static void test_self_test(void)
{
    start();
    g_bus.ecu_connected = false;
    run("selbsttest");
    CHECK(has("NIE am Auto") && g_bus.sent_count == 0);
    run("selbsttest ja");
    CHECK(has("Selbsttest bestanden") && g_bus.sent_count == 1 && g_bus.mode == CAN_MODE_LISTEN);
    CHECK(g_bus.sent[0].mode == CAN_MODE_SELF_TEST);

    g_bus.module_broken = true;
    run("selbsttest ja");
    CHECK(has("NICHT bestanden") && g_bus.mode == CAN_MODE_LISTEN);

    /* something is connected after all */
    g_bus.module_broken = false;
    g_bus.sent_count = 0;
    g_bus.noise_period_ms = 500;
    g_bus.noise_per_period = 1;
    run("selbsttest ja");
    CHECK(has("Abgebrochen") && g_bus.sent_count == 0 && g_bus.mode == CAN_MODE_LISTEN);
}

/* ---- Random typing ---- */

static void test_random_commands(void)
{
    static const char *const words[] = {
        "freigabe", "stopp", "pids", "wert", "werte", "live", "fehler", "did", "hoeren", "status",
        "0C", "04", "14", "2E", "7E0", "710", "714", "7DF", "F190", "202F", "FFFF", "ja", "\xff", "%s%n",
    };
    const unsigned word_count = sizeof(words) / sizeof(words[0]);

    srand(1);
    start();
    for (int i = 0; i < 3000; i++) {
        char line[80] = "";
        const int parts = 1 + rand() % 4;
        for (int k = 0; k < parts; k++) {
            strcat(line, words[(unsigned)rand() % word_count]);
            strcat(line, " ");
        }
        if (rand() % 3 == 0) {
            run("freigabe");
        }
        g_bus.sent_count = 0;
        g_bus.ecu.muted = rand() % 8 == 0;
        g_bus.ecu_connected = rand() % 8 != 0;
        type_later(rand() % 2 == 0 ? "" : "stopp", 3000);
        run(line);
        for (int k = 0; k < g_bus.sent_count; k++) {
            if (g_bus.sent[k].mode != CAN_MODE_NORMAL ||
                tx_allow_list_check(&g_bus.sent[k].frame) != TX_ALLOWED) {
                CHECK(!"verbotene Nachricht");
            }
        }
        CHECK(g_bus.sent_count < FAKE_BUS_LOG);
    }
    CHECK(g_bus.counters.refused == 0);
    CHECK(g_bus.counters.sent > 1000);
}

int main(void)
{
    test_silent_by_default();
    test_values();
    test_raw_line();
    test_pids();
    test_fault_codes();
    test_did();
    test_client();
    test_session_expires();
    test_no_answers();
    test_bus_problems();
    test_live();
    test_listen();
    test_self_test();
    test_random_commands();
    return finish();
}
