/**
 * @file s2e_protocol.h
 * @brief Serial to Ethernet 프로토콜 인터페이스 정의
 *
 * 이 헤더는 모든 S2E 프로토콜 핸들러가 구현해야 하는 공통 인터페이스를 정의합니다.
 * 이를 통해 각 프로토콜(TCP, UDP, MQTT, Modbus)을 독립적인 모듈로 분리할 수 있습니다.
 */

#ifndef __S2E_PROTOCOL_H__
#define __S2E_PROTOCOL_H__

#include <stdint.h>

/* 프로토콜 타입 정의 */
typedef enum {
    S2E_PROTOCOL_TCP_CLIENT = 0,
    S2E_PROTOCOL_TCP_SERVER = 1,
    S2E_PROTOCOL_TCP_MIXED = 2,
    S2E_PROTOCOL_UDP = 3,
    S2E_PROTOCOL_SSL_TCP_CLIENT = 4,
    S2E_PROTOCOL_MQTT_CLIENT = 5,
    S2E_PROTOCOL_MQTTS_CLIENT = 6,
    S2E_PROTOCOL_MODBUS_RTU = 7,
    S2E_PROTOCOL_MODBUS_ASCII = 8,
    S2E_PROTOCOL_MODBUS_TCP = 9,
} s2e_protocol_type_t;

/* 프로토콜 상태 */
typedef enum {
    S2E_STATE_BOOT = 0,
    S2E_STATE_OPEN = 1,
    S2E_STATE_CONNECT = 2,
    S2E_STATE_UPGRADE = 3,
    S2E_STATE_ATMODE = 4,
} s2e_state_t;

/* 프로토콜 핸들러 함수 포인터 타입 */
typedef void (*s2e_protocol_handler_t)(uint8_t sock);
typedef int (*s2e_protocol_init_t)(void);
typedef int (*s2e_protocol_deinit_t)(void);

/**
 * @brief 프로토콜 핸들러 인터페이스
 *
 * 각 프로토콜 모듈은 이 구조체를 구현하여 등록합니다.
 */
typedef struct {
    const char *name;                           // 프로토콜 이름 (예: "TCP Client")
    s2e_protocol_type_t type;                   // 프로토콜 타입
    s2e_protocol_init_t init;                   // 초기화 함수
    s2e_protocol_handler_t process;             // 메인 처리 함수
    s2e_protocol_deinit_t deinit;               // 정리 함수
} s2e_protocol_interface_t;

/**
 * @brief 프로토콜 핸들러 등록 함수
 *
 * 각 프로토콜 모듈은 초기화 시 이 함수를 호출하여 자신을 등록합니다.
 *
 * @param interface 등록할 프로토콜 인터페이스
 * @return 0: 성공, -1: 실패
 */
int s2e_register_protocol(const s2e_protocol_interface_t *interface);

/**
 * @brief 등록된 프로토콜 핸들러 가져오기
 *
 * @param type 프로토콜 타입
 * @return 프로토콜 인터페이스 포인터 또는 NULL
 */
const s2e_protocol_interface_t* s2e_get_protocol_handler(s2e_protocol_type_t type);

/**
 * @brief 프로토콜 처리 함수 실행
 *
 * @param type 실행할 프로토콜 타입
 * @param sock 소켓 번호
 */
void s2e_process_protocol(s2e_protocol_type_t type, uint8_t sock);

#endif // __S2E_PROTOCOL_H__
