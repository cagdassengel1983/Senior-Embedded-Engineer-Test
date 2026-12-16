#ifndef TEKNOTEL_PROTOCOL_H
#define TEKNOTEL_PROTOCOL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Wire Format:
 * [SOF1=0xAA][SOF2=0x55][CMD:1][LEN:1][PAYLOAD:LEN][CRC8:1]
 * CRC-8 (poly 0x07, init 0x00) covers CMD, LEN, and PAYLOAD.
 * All multi-byte integers in PAYLOAD are Big-Endian (network byte order). */

#define PROTO_SOF1           0xAAU
#define PROTO_SOF2           0x55U
#define PROTO_MAX_PAYLOAD    16U
#define PROTO_HEADER_SIZE    4U
#define PROTO_CRC_SIZE       1U
#define PROTO_MAX_FRAME_SIZE (PROTO_HEADER_SIZE + PROTO_MAX_PAYLOAD + PROTO_CRC_SIZE)

#define CMD_GET_STATUS       0x01U
#define CMD_SET_SETPOINT     0x02U
#define CMD_STATUS_RESP      0x81U
#define CMD_ACK              0x82U

#define ACK_OK               0x00U
#define ACK_ERR_INVALID      0x01U

typedef struct {
    uint8_t cmd;
    uint8_t len;
    uint8_t payload[PROTO_MAX_PAYLOAD];
} proto_frame_t;

typedef enum {
    PARSE_SOF1 = 0,
    PARSE_SOF2,
    PARSE_CMD,
    PARSE_LEN,
    PARSE_PAYLOAD,
    PARSE_CRC
} proto_parse_state_t;

typedef struct {
    proto_parse_state_t state;
    proto_frame_t frame;
    uint8_t payload_idx;
} proto_parser_t;

uint8_t proto_crc8(const uint8_t *data, size_t len);
void    proto_parser_init(proto_parser_t *parser);
bool    proto_parser_feed(proto_parser_t *parser, uint8_t byte, proto_frame_t *out_frame);
size_t  proto_encode(const proto_frame_t *frame, uint8_t *out_buf, size_t out_cap);

int16_t proto_decode_i16_be(const uint8_t *buf);
void    proto_encode_i16_be(int16_t val, uint8_t *buf);
void    proto_encode_u16_be(uint16_t val, uint8_t *buf);

#endif /* TEKNOTEL_PROTOCOL_H */
