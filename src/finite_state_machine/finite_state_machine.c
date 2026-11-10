#include <finite_state_machine/finite_state_machine.h>
#include <stdio.h>
#include <stdlib.h>
#include <test/test.h>

struct finite_state_machine_s {
        size_t num_states;
        size_t num_symbols;
        size_t initial_state;
        size_t failure_state;
        size_t current_state;
        size_t transition_matrix[];
};

static inline size_t current_index(finite_state_machine_t machine,
                                   size_t symbol);
static inline size_t machine_index(finite_state_machine_t machine,
                                   size_t initial_state, size_t symbol);

finite_state_machine_t create_finite_state_machine(size_t num_states,
                                                   size_t num_symbols,
                                                   size_t initial_state,
                                                   size_t failure_state) {
        const size_t size_transition_matrix = num_states * num_symbols;

        auto machine = (finite_state_machine_t)malloc(
            sizeof(struct finite_state_machine_s) +
            sizeof(size_t) * size_transition_matrix);

        machine->num_states    = num_states;
        machine->num_symbols   = num_symbols;
        machine->initial_state = initial_state;
        machine->failure_state = failure_state;
        machine->current_state = initial_state;

        for (size_t index = 0; index < size_transition_matrix; index++) {
                machine->transition_matrix[index] = failure_state;
        }
        return machine;
}
void finite_state_machine_connect(finite_state_machine_t machine,
                                  size_t source, size_t transition,
                                  size_t target) {
        machine
            ->transition_matrix[machine_index(machine, source, transition)] =
            target;
}

void finite_state_machine_connect_transition_range(
    finite_state_machine_t machine, size_t source, size_t first_transition,
    size_t last_transition, size_t target) {
        for (size_t transition = first_transition;
             transition < last_transition; transition++) {
                finite_state_machine_connect(machine, source, transition,
                                             target);
        }
}

void finite_state_machine_reset(finite_state_machine_t machine) {
        machine->current_state = machine->initial_state;
}

size_t finite_state_machine_update(finite_state_machine_t machine,
                                   size_t symbol) {
        machine->current_state =
            machine->transition_matrix[current_index(machine, symbol)];
        return machine->current_state;
}

void free_finite_state_machine(finite_state_machine_t machine) {
        free(machine);
}

static inline size_t current_index(finite_state_machine_t machine,
                                   size_t symbol) {
        return machine_index(machine, machine->current_state, symbol);
}

static inline size_t machine_index(finite_state_machine_t machine,
                                   size_t initial_state, size_t symbol) {
        return initial_state * machine->num_symbols + symbol;
}
constexpr size_t NUM_TEST_STATES    = 4;
constexpr size_t NUM_TEST_SYMBOLS   = 4;
constexpr size_t INITIAL_TEST_STATE = 0;
constexpr size_t FAILURE_TEST_STATE = 3;

new_test(FiniteStateMachineCreatedCorrectly) {
        finite_state_machine_t machine = create_finite_state_machine(
            NUM_TEST_STATES, NUM_TEST_SYMBOLS, INITIAL_TEST_STATE,
            FAILURE_TEST_STATE);

        assert_that(machine->num_states == NUM_TEST_STATES);
        assert_that(machine->num_symbols == NUM_TEST_SYMBOLS);
        assert_that(machine->initial_state == INITIAL_TEST_STATE);
        assert_that(machine->failure_state == FAILURE_TEST_STATE);
        assert_that(machine->current_state == INITIAL_TEST_STATE);
        for (size_t index = 0; index < 16; index++) {
                assert_that(machine->transition_matrix[index] ==
                            FAILURE_TEST_STATE);
        }
        free_finite_state_machine(machine);
}

new_test(FiniteStateMachineWithNoConnectionsTransitionToFailureState) {
        finite_state_machine_t machine = create_finite_state_machine(
            NUM_TEST_STATES, NUM_TEST_SYMBOLS, INITIAL_TEST_STATE,
            FAILURE_TEST_STATE);

        assert_that(finite_state_machine_update(machine, 2) ==
                    FAILURE_TEST_STATE);
        free_finite_state_machine(machine);
}

new_test(FiniteStateMachineCircularConnectionPath) {
        finite_state_machine_t machine = create_finite_state_machine(
            NUM_TEST_STATES, NUM_TEST_SYMBOLS, INITIAL_TEST_STATE,
            FAILURE_TEST_STATE);

        finite_state_machine_connect(machine, INITIAL_TEST_STATE, 0, 1);
        finite_state_machine_connect(machine, 1, 1, 2);
        finite_state_machine_connect(machine, 2, 2, INITIAL_TEST_STATE);

        assert_that(finite_state_machine_update(machine, 0) == 1);
        assert_that(finite_state_machine_update(machine, 1) == 2);
        assert_that(finite_state_machine_update(machine, 2) ==
                    INITIAL_TEST_STATE);
        free_finite_state_machine(machine);
}

new_test(FiniteStateMachineResetingWorks) {
        finite_state_machine_t machine = create_finite_state_machine(
            NUM_TEST_STATES, NUM_TEST_SYMBOLS, INITIAL_TEST_STATE,
            FAILURE_TEST_STATE);

        machine->current_state = 2;
        finite_state_machine_reset(machine);
        assert_that(machine->current_state == INITIAL_TEST_STATE);
        free_finite_state_machine(machine);
}

new_test(FiniteStateMachineConnectRangeOfSymbols) {
        finite_state_machine_t machine = create_finite_state_machine(
            NUM_TEST_STATES, NUM_TEST_SYMBOLS, INITIAL_TEST_STATE,
            FAILURE_TEST_STATE);
        finite_state_machine_connect_transition_range(
            machine, INITIAL_TEST_STATE, 0, 3, 1);
        assert_that(finite_state_machine_update(machine, 0) == 1);
        finite_state_machine_reset(machine);
        assert_that(finite_state_machine_update(machine, 1) == 1);
        finite_state_machine_reset(machine);
        assert_that(finite_state_machine_update(machine, 2) == 1);
        free_finite_state_machine(machine);
}
