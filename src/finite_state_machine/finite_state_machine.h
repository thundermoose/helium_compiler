#ifndef FINITE_STATE_MACHINE_H
#define FINITE_STATE_MACHINE_H

#include <stddef.h>

typedef struct finite_state_machine_s *finite_state_machine_t;

finite_state_machine_t create_finite_state_machine(size_t num_states,
                                                   size_t num_symbols,
                                                   size_t initial_state,
                                                   size_t failure_state);
void finite_state_machine_connect(finite_state_machine_t machine,
                                  size_t source, size_t transition,
                                  size_t target);

void finite_state_machine_connect_transition_range(
    finite_state_machine_t machine, size_t source, size_t first_transition,
    size_t last_transition, size_t target);

void finite_state_machine_reset(finite_state_machine_t machine);

size_t finite_state_machine_update(finite_state_machine_t machine,
                                   size_t symbol);

void free_finite_state_machine(finite_state_machine_t machine);

#endif
