#include <assert.h>
#include <finite_state_machine/finite_state_machine.h>
#include <number_parser/number_parser.h>
#include <stdio.h>
#include <string.h>
#include <test/test.h>

typedef enum : size_t {
        InitialState,
        FailureState,
        ParsingBaseMode,
        ReadyToParseBinInteger,
        ReadyToParseOctInteger,
        ReadyToParseHexInteger,
	ReadyToParseDecimalPart,
        ParsingDecInteger,
        ParsingBinInteger,
        ParsingOctInteger,
        ParsingHexInteger,
	ParsingDecimalPart,
        ParsingDecIntegerUnderScore,
        ParsingBinIntegerUnderScore,
        ParsingOctIntegerUnderScore,
        ParsingHexIntegerUnderScore,
	ParsingDecimalPartUnderScore,
        ParsingDecIntegerPresision,
        ParsingDecIntegerPresision16,
        ParsingDecIntegerPresision32,
        ParsingDecIntegerPresision64,
        Parsed8BitInteger,
        Parsed16BitInteger,
        Parsed32BitInteger,
        Parsed64BitInteger,
        Parsed8BitFloat,
        Parsed16BitFloat,
        Parsed32BitFloat,
        Parsed64BitFloat,
} parser_states_t;
constexpr size_t NUM_PARSER_STATES = 23;

typedef struct {
        uint64_t integer_part;
        bool integer_part_overflow;
	uint64_t decimal_part;
	bool decimal_part_overflow;
} accumulator_t;

constexpr size_t NUM_SYMBOLS = 256;

constexpr accumulator_t ZERO_ACCUMULATOR = {.integer_part          = 0,
                                            .integer_part_overflow = false};

constexpr uint64_t max_uint64 = 0xFFFFFFFFFFFFFFFF;

static inline bool has_parsed_number(parser_states_t state);

static inline number_type_t get_type(parser_states_t state);

static inline uint8_t get_num_bytes(parser_states_t state);

static inline uint64_t get_base(parser_states_t state);

static inline uint64_t get_value(parser_states_t state, unsigned char symbol);

static void construct_number_bytes(number_t *number,
                                   accumulator_t *accumulator);

static inline bool should_accumulate(parser_states_t state);

static void accumulate(accumulator_t *accumulator, parser_states_t state,
                       unsigned char symbol);

static inline number_error_t get_error(accumulator_t accumulator);

number_parse_result_t parse_number(const unsigned char code[],
                                   size_t code_length) {
        finite_state_machine_t machine = create_finite_state_machine(
            NUM_PARSER_STATES, NUM_SYMBOLS, InitialState, FailureState);
        // Initial state transitions
        finite_state_machine_connect_transition_range(
            machine, InitialState, (size_t)'1', 1 + (size_t)'9',
            ParsingDecInteger);
        finite_state_machine_connect(machine, InitialState, (size_t)'0',
                                     ParsingBaseMode);
        // Parsing base mode
        finite_state_machine_connect(machine, ParsingBaseMode, (size_t)'b',
                                     ReadyToParseBinInteger);
        finite_state_machine_connect(machine, ParsingBaseMode, (size_t)'o',
                                     ReadyToParseOctInteger);
        finite_state_machine_connect(machine, ParsingBaseMode, (size_t)'x',
                                     ReadyToParseHexInteger);
        // Normal base 2 integer mode
        finite_state_machine_connect_transition_range(
            machine, ReadyToParseBinInteger, (size_t)'0', 1 + (size_t)'1',
            ParsingBinInteger);
        finite_state_machine_connect_transition_range(
            machine, ParsingBinInteger, 0, NUM_SYMBOLS, Parsed32BitInteger);
        finite_state_machine_connect_transition_range(
            machine, ParsingBinInteger, (size_t)'0', 1 + (size_t)'1',
            ParsingBinInteger);
        finite_state_machine_connect(machine, ParsingBinInteger, (size_t)('_'),
                                     ParsingBinIntegerUnderScore);
        finite_state_machine_connect_transition_range(
            machine, ParsingBinIntegerUnderScore, (size_t)'0', 1 + (size_t)'1',
            ParsingBinInteger);
        finite_state_machine_connect(machine, ParsingBinIntegerUnderScore,
                                     (size_t)('i'),
                                     ParsingDecIntegerPresision);

        // Normal base 8 integer mode
        finite_state_machine_connect_transition_range(
            machine, ReadyToParseOctInteger, (size_t)'0', 1 + (size_t)'7',
            ParsingOctInteger);
        finite_state_machine_connect_transition_range(
            machine, ParsingOctInteger, 0, NUM_SYMBOLS, Parsed32BitInteger);
        finite_state_machine_connect_transition_range(
            machine, ParsingOctInteger, (size_t)'0', 1 + (size_t)'7',
            ParsingOctInteger);
        finite_state_machine_connect(machine, ParsingOctInteger, (size_t)('_'),
                                     ParsingOctIntegerUnderScore);
        finite_state_machine_connect_transition_range(
            machine, ParsingOctIntegerUnderScore, (size_t)'0', 1 + (size_t)'7',
            ParsingOctInteger);
        finite_state_machine_connect(machine, ParsingOctIntegerUnderScore,
                                     (size_t)('i'),
                                     ParsingDecIntegerPresision);

        // Normal base 10 integer mode
        finite_state_machine_connect_transition_range(
            machine, ParsingDecInteger, 0, NUM_SYMBOLS, Parsed32BitInteger);
        finite_state_machine_connect_transition_range(
            machine, ParsingDecInteger, (size_t)'0', 1 + (size_t)'9',
            ParsingDecInteger);
        finite_state_machine_connect(machine, ParsingDecInteger, (size_t)('_'),
                                     ParsingDecIntegerUnderScore);
        finite_state_machine_connect_transition_range(
            machine, ParsingDecIntegerUnderScore, (size_t)'0', 1 + (size_t)'9',
            ParsingDecInteger);
        finite_state_machine_connect(machine, ParsingDecIntegerUnderScore,
                                     (size_t)('i'),
                                     ParsingDecIntegerPresision);

        // Base 16 integer mode
        finite_state_machine_connect_transition_range(
            machine, ReadyToParseHexInteger, (size_t)'0', 1 + (size_t)'9',
            ParsingHexInteger);
        finite_state_machine_connect_transition_range(
            machine, ReadyToParseHexInteger, (size_t)'a', 1 + (size_t)'f',
            ParsingHexInteger);
        finite_state_machine_connect_transition_range(
            machine, ReadyToParseHexInteger, (size_t)'A', 1 + (size_t)'F',
            ParsingHexInteger);
        finite_state_machine_connect_transition_range(
            machine, ParsingHexInteger, 0, NUM_SYMBOLS, Parsed32BitInteger);
        finite_state_machine_connect_transition_range(
            machine, ParsingHexInteger, (size_t)'0', 1 + (size_t)'9',
            ParsingHexInteger);
        finite_state_machine_connect_transition_range(
            machine, ParsingHexInteger, (size_t)'a', 1 + (size_t)'f',
            ParsingHexInteger);
        finite_state_machine_connect_transition_range(
            machine, ParsingHexInteger, (size_t)'A', 1 + (size_t)'F',
            ParsingHexInteger);
        finite_state_machine_connect(machine, ParsingHexInteger, (size_t)('_'),
                                     ParsingHexIntegerUnderScore);
        finite_state_machine_connect_transition_range(
            machine, ParsingHexIntegerUnderScore, (size_t)'0', 1 + (size_t)'9',
            ParsingHexInteger);
        finite_state_machine_connect_transition_range(
            machine, ParsingHexIntegerUnderScore, (size_t)'a', 1 + (size_t)'f',
            ParsingHexInteger);
        finite_state_machine_connect_transition_range(
            machine, ParsingHexIntegerUnderScore, (size_t)'A', 1 + (size_t)'F',
            ParsingHexInteger);
        finite_state_machine_connect(machine, ParsingHexIntegerUnderScore,
                                     (size_t)('i'),
                                     ParsingDecIntegerPresision);

        // Integer presision mode (base independent)
        finite_state_machine_connect(machine, ParsingDecIntegerPresision,
                                     (size_t)'1',
                                     ParsingDecIntegerPresision16);
        finite_state_machine_connect(machine, ParsingDecIntegerPresision,
                                     (size_t)'8', Parsed8BitInteger);
        finite_state_machine_connect(machine, ParsingDecIntegerPresision,
                                     (size_t)'3',
                                     ParsingDecIntegerPresision32);
        finite_state_machine_connect(machine, ParsingDecIntegerPresision,
                                     (size_t)'6',
                                     ParsingDecIntegerPresision64);
        finite_state_machine_connect(machine, ParsingDecIntegerPresision16,
                                     (size_t)'6', Parsed16BitInteger);
        finite_state_machine_connect(machine, ParsingDecIntegerPresision32,
                                     (size_t)'2', Parsed32BitInteger);
        finite_state_machine_connect(machine, ParsingDecIntegerPresision64,
                                     (size_t)'4', Parsed64BitInteger);

        accumulator_t accumulator = ZERO_ACCUMULATOR;
        for (size_t index = 0; index <= code_length; index++) {
                unsigned char symbol =
                    index < code_length ? code[index] : '\0';
                parser_states_t state =
                    finite_state_machine_update(machine, symbol);
                if (state == FailureState) {
                        break;
                }
                if (has_parsed_number(state)) {
                        number_t number = {.type      = get_type(state),
                                           .num_bytes = get_num_bytes(state)};
                        construct_number_bytes(&number, &accumulator);
                        return (number_parse_result_t){
                            .parsed_number = number,
                            .start         = code,
                            .stop          = code + index - 1,
                            .error         = get_error(accumulator)};
                } else if (should_accumulate(state)) {
                        accumulate(&accumulator, state, code[index]);
                }
        }
        return (number_parse_result_t){
            .parsed_number = {.type = NotANumber, .num_bytes = 0},
            .start         = NULL,
            .stop          = NULL,
            .error         = NoNumberParsed
        };
}

static inline bool has_parsed_number(parser_states_t state) {
        switch (state) {
        case Parsed8BitInteger:
        case Parsed16BitInteger:
        case Parsed32BitInteger:
        case Parsed64BitInteger:
                return true;
        default:
                return false;
        }
}

static inline number_type_t get_type(parser_states_t state) {
        switch (state) {
        case Parsed8BitInteger:
        case Parsed16BitInteger:
        case Parsed32BitInteger:
        case Parsed64BitInteger:
                return Integer;
        default:
                return NotANumber;
        }
}

static inline uint8_t get_num_bytes(parser_states_t state) {
        switch (state) {
        case Parsed8BitInteger:
                return 1;
        case Parsed16BitInteger:
                return 2;
        case Parsed32BitInteger:
                return 4;
        case Parsed64BitInteger:
                return 8;
        default:
                return 0;
        }
}

static void construct_number_bytes(number_t *number,
                                   accumulator_t *accumulator) {
        const uint64_t mask = max_uint64 >> (8 * (8 - number->num_bytes));
        switch (number->type) {
        case Integer:
                union {
                        uint8_t bytes[MAX_NUM_BYTES];
                        uint64_t full;
                } value = {.full = accumulator->integer_part};
                if (value.full > mask) {
                        accumulator->integer_part_overflow = true;
                } else if (!accumulator->integer_part_overflow) {
                        memcpy(number->bytes, value.bytes, number->num_bytes);
                }
                break;
        default:
                break;
        }
}

static inline bool should_accumulate(parser_states_t state) {
        switch (state) {
        case ParsingBinInteger:
        case ParsingOctInteger:
        case ParsingDecInteger:
        case ParsingHexInteger:
                return true;
        default:
                return false;
        }
}

static void accumulate(accumulator_t *accumulator, parser_states_t state,
                       unsigned char symbol) {
        const auto base  = get_base(state);
        const auto value = get_value(state, symbol);
        switch (state) {
        case ParsingBinInteger:
        case ParsingOctInteger:
        case ParsingDecInteger:
        case ParsingHexInteger: {
                if (accumulator->integer_part > max_uint64 / base ||
                    accumulator->integer_part * base > max_uint64 - value) {
                        accumulator->integer_part_overflow = true;
                } else {
                        accumulator->integer_part *= base;
                        accumulator->integer_part += value;
                }
        } break;
        default:
                break;
        }
}

static inline uint64_t get_base(parser_states_t state) {
        switch (state) {
        case ParsingBinInteger:
                return 2;
        case ParsingOctInteger:
                return 8;
        case ParsingDecInteger:
                return 10;
        case ParsingHexInteger:
                return 16;
        default:
                return 0;
        }
}

static inline uint64_t get_value(parser_states_t state, unsigned char symbol) {
        switch (state) {
        case ParsingBinInteger:
                assert('0' <= symbol && symbol <= '1');
        case ParsingOctInteger:
                assert('0' <= symbol && symbol <= '7');
        case ParsingDecInteger:
                assert('0' <= symbol && symbol <= '9');
                return (uint64_t)(symbol - '0');
        case ParsingHexInteger:
                if ('0' <= symbol && symbol <= '9') {
                        return (uint64_t)(symbol - '0');
                } else if ('a' <= symbol && symbol <= 'f') {
                        return (uint64_t)(symbol - 'a') + 10;
                } else if ('A' <= symbol && symbol <= 'F') {
                        return (uint64_t)(symbol - 'A') + 10;
                } else {
                        assert(false);
                }
                break;
        default:
                return 0xFFFFFFFFFFFFFFFFL;
        }
}

static inline number_error_t get_error(accumulator_t accumulator) {
        if (accumulator.integer_part_overflow) {
                return IntegerOverflow;
        } else {
                return NoError;
        }
}
new_test(CanParse8bitIntegerCorrect) {
        constexpr char code[]            = "234_i8";
        constexpr size_t code_length     = sizeof(code);
        constexpr uint8_t expected_value = 234;
        auto result = parse_number((const unsigned char *)code, code_length);
        assert_that(result.parsed_number.type == Integer);
        assert_that(result.parsed_number.num_bytes == 1);
        uint8_t value = *(uint8_t *)(result.parsed_number.bytes);
        assert_that(value == expected_value);
}
new_test(CanParse16bitIntegerCorrect) {
        constexpr char code[]             = "12345_i16";
        constexpr size_t code_length      = sizeof(code);
        constexpr uint16_t expected_value = 12345;
        auto result = parse_number((const unsigned char *)code, code_length);
        assert_that(result.parsed_number.type == Integer);
        assert_that(result.parsed_number.num_bytes == 2);
        uint16_t value = *(uint16_t *)(result.parsed_number.bytes);
	printf("value: %u, expected: %u, error: %d\n",
		value, expected_value, result.error);
        assert_that(value == expected_value);
}
new_test(CanParse32bitIntegerNoPresisionCorrect) {
        constexpr char code[]             = "123459";
        constexpr size_t code_length      = sizeof(code);
        constexpr uint32_t expected_value = 123459;
        auto result = parse_number((const unsigned char *)code, code_length);
        assert_that(result.parsed_number.type == Integer);
        assert_that(result.parsed_number.num_bytes == 4);
        uint32_t value = *(uint32_t *)(result.parsed_number.bytes);
        assert_that(value == expected_value);
}

new_test(CanParse32bitIntegerCorrect) {
        constexpr char code[]             = "12345_i32";
        constexpr size_t code_length      = sizeof(code);
        constexpr uint32_t expected_value = 12345;
        auto result = parse_number((const unsigned char *)code, code_length);
        assert_that(result.parsed_number.type == Integer);
        assert_that(result.parsed_number.num_bytes == 4);
        uint32_t value = *(uint32_t *)(result.parsed_number.bytes);
        printf("value: %u, expected: %u\n", value, expected_value);
        assert_that(value == expected_value);
}

new_test(CanParse64bitIntegerCorrect) {
        constexpr char code[]            = "12345_i64";
        constexpr size_t code_length     = sizeof(code);
        constexpr int64_t expected_value = 12345;
        auto result = parse_number((const unsigned char *)code, code_length);
        assert_that(result.parsed_number.type == Integer);
        assert_that(result.parsed_number.num_bytes == 8);
        int64_t value = *(int64_t *)(result.parsed_number.bytes);
        assert_that(value == expected_value);
}

new_test(CanParse32BitBinaryIntegerCorrect) {
        constexpr char code[]             = "0b0110_1010";
        constexpr size_t code_length      = sizeof(code);
        constexpr uint32_t expected_value = 0x6A;
        auto result = parse_number((const unsigned char *)code, code_length);
        assert_that(result.parsed_number.type == Integer);
        assert_that(result.parsed_number.num_bytes == 4);
        uint32_t value = *(uint32_t *)(result.parsed_number.bytes);
        printf("value: %08X, expected %08X\n", value, expected_value);
        assert_that(value == expected_value);
}

new_test(CanParse64BitBinaryIntegerCorrect) {
        constexpr char code[]            = "0b01101010_i64";
        constexpr size_t code_length     = sizeof(code);
        constexpr int64_t expected_value = 0x6A;
        auto result = parse_number((const unsigned char *)code, code_length);
        assert_that(result.parsed_number.type == Integer);
        assert_that(result.parsed_number.num_bytes == 8);
        uint64_t value = *(uint64_t *)(result.parsed_number.bytes);
        printf("value: %016lX, expected %016lX\n", value, expected_value);
        assert_that(value == expected_value);
}

new_test(CanParse32BitOctalIntegerCorrect) {
        constexpr char code[]             = "0o16723";
        constexpr size_t code_length      = sizeof(code);
        constexpr uint32_t expected_value = 7635;
        auto result = parse_number((const unsigned char *)code, code_length);
        assert_that(result.parsed_number.type == Integer);
        assert_that(result.parsed_number.num_bytes == 4);
        uint32_t value = *(uint32_t *)(result.parsed_number.bytes);
        printf("value: %08X, expected %08X\n", value, expected_value);
        printf("error: %d\n", result.error);
        assert_that(value == expected_value);
}

new_test(CanParse64BitOctalIntegerCorrect) {
        constexpr char code[]            = "0o16723_i64";
        constexpr size_t code_length     = sizeof(code);
        constexpr int64_t expected_value = 7635;
        auto result = parse_number((const unsigned char *)code, code_length);
        assert_that(result.parsed_number.type == Integer);
        assert_that(result.parsed_number.num_bytes == 8);
        uint64_t value = *(uint64_t *)(result.parsed_number.bytes);
        printf("value: %016lX, expected %016lX\n", value, expected_value);
        assert_that(value == expected_value);
}
new_test(CanParse32BitHexaDecimalIntegerCorrect) {
        constexpr char code[]             = "0x12ABCDEF";
        constexpr size_t code_length      = sizeof(code);
        constexpr uint32_t expected_value = 0x12ABCDEF;
        auto result = parse_number((const unsigned char *)code, code_length);
        assert_that(result.parsed_number.type == Integer);
        assert_that(result.parsed_number.num_bytes == 4);
        uint32_t value = *(uint32_t *)(result.parsed_number.bytes);
        printf("value: %08X, expected %08X\n", value, expected_value);
        assert_that(value == expected_value);
}

new_test(CanParse64BitHexaDecimalIntegerCorrect) {
        constexpr char code[]            = "0x12ABCDEF_i64";
        constexpr size_t code_length     = sizeof(code);
        constexpr int64_t expected_value = 0x12ABCDEF;
        auto result = parse_number((const unsigned char *)code, code_length);
        assert_that(result.parsed_number.type == Integer);
        assert_that(result.parsed_number.num_bytes == 8);
        uint64_t value = *(uint64_t *)(result.parsed_number.bytes);
        printf("value: %016lX, expected %016lX\n", value, expected_value);
        assert_that(value == expected_value);
}

new_test(IntegerOverflowDetectedInToLong32BitInteger) {
        constexpr char code[]        = "12341723967412";
        constexpr size_t code_length = sizeof(code);
        auto result = parse_number((const unsigned char *)code, code_length);
        assert_that(result.error == IntegerOverflow);
        assert_that(result.parsed_number.type == Integer);
        assert_that(result.parsed_number.num_bytes == 4);
        uint32_t value = *(uint32_t *)(result.parsed_number.bytes);
        printf("value: %u, input %s\n", value, code);
}

new_test(IntegerOverflowDetectedInToLong64BitInteger) {
        constexpr char code[]        = "123417239674123987416238741_i64";
        constexpr size_t code_length = sizeof(code);
        auto result = parse_number((const unsigned char *)code, code_length);
        assert_that(result.error == IntegerOverflow);
        assert_that(result.parsed_number.type == Integer);
        assert_that(result.parsed_number.num_bytes == 8);
        uint64_t value = *(uint64_t *)(result.parsed_number.bytes);
        printf("value: %lu, input %s\n", value, code);
}
