#ifndef RUMBA_COMMS_H
#define RUMBA_COMMS_H

#include <stdint.h>
#include <stdbool.h>

// Parse incoming data from the RUMBA32
void rumba_parse_incoming_json(const char* json_string);

// Send commands down to the RUMBA32
void rumba_comms_send_heartbeat(void);

// UPDATED: Now accepts all 4 motor speeds + thickness
void rumba_comms_send_start_recipe(uint16_t thickness, float conv, float carriage, float chain, float feed);

void rumba_comms_send_stop(void);
void rumba_comms_send_jog_motor(const char* motor, const char* dir, float speed);

#endif // RUMBA_COMMS_H