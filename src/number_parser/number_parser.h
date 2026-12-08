#ifndef NUMBER_PARSER_H
#define NUMBER_PARSER_H

#include <stddef.h>
#include <stdint.h>

constexpr uint8_t MAX_NUM_BYTES = 8;

typedef enum {
        NotANumber,
        Integer,
        Float
} number_type_t;

typedef enum {
        NoError,
        IntegerOverflow,
        MantisaOverflow,
        ExponentOverflow,
        NoNumberParsed
} number_error_t;

typedef struct {
        number_type_t type;
        uint8_t num_bytes;
        uint8_t bytes[MAX_NUM_BYTES];
} number_t;

typedef struct {
        number_t parsed_number;
        const unsigned char *start;
        const unsigned char *stop;
        number_error_t error;
} number_parse_result_t;

number_parse_result_t parse_number(const unsigned char code[],
                                   size_t code_length);

#endif
