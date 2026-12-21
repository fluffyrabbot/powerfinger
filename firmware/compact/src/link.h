// SPDX-License-Identifier: MIT
#pragma once

#include "input.h"

#define PF_SNAPSHOT_BYTES 20

struct pf_session {
    uint32_t generation;
    bool capture;  // calibrated and subscribed in the pointer test
    bool notify;   // includes sending a neutral report before calibration
    struct pf_profile profile;
};

int pf_link_start(void);
int pf_link_service(void);
struct pf_session pf_session_get(void);
void pf_publish(uint32_t generation, const uint8_t snapshot[PF_SNAPSHOT_BYTES]);
int pf_offer(uint32_t generation, uint32_t contact, const uint8_t report[PF_REPORT_BYTES]);

// Native board callbacks. ISR and radio paths only signal the worker.
uint32_t pf_contact_generation(void);
void pf_wake(void);
