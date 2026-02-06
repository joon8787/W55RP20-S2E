/**
 * @file protocol_registry.c
 * @brief S2E 프로토콜 레지스트리 구현
 *
 * 프로토콜 핸들러를 등록하고 관리하는 레지스트리입니다.
 * 이를 통해 런타임에 사용 가능한 프로토콜을 동적으로 관리할 수 있습니다.
 */

#include "s2e_protocol.h"
#include <string.h>
#include <stdio.h>

/* 최대 등록 가능한 프로토콜 개수 */
#define MAX_PROTOCOLS 10

/* 프로토콜 레지스트리 */
static struct {
    const s2e_protocol_interface_t *handlers[MAX_PROTOCOLS];
    uint8_t count;
    uint8_t initialized;
} protocol_registry = {
    .count = 0,
    .initialized = 0
};

/**
 * @brief 프로토콜 핸들러 등록
 *
 * @param interface 등록할 프로토콜 인터페이스
 * @return 0: 성공, -1: 실패
 */
int s2e_register_protocol(const s2e_protocol_interface_t *interface)
{
    if (interface == NULL) {
        printf("[ERROR] s2e_register_protocol: NULL interface\r\n");
        return -1;
    }

    if (protocol_registry.count >= MAX_PROTOCOLS) {
        printf("[ERROR] s2e_register_protocol: Registry full\r\n");
        return -1;
    }

    /* 중복 등록 체크 */
    for (uint8_t i = 0; i < protocol_registry.count; i++) {
        if (protocol_registry.handlers[i]->type == interface->type) {
            printf("[WARN] s2e_register_protocol: Protocol %s already registered\r\n",
                   interface->name);
            return -1;
        }
    }

    /* 등록 */
    protocol_registry.handlers[protocol_registry.count] = interface;
    protocol_registry.count++;

    printf("[INFO] Protocol '%s' (type=%d) registered successfully\r\n",
           interface->name, interface->type);

    return 0;
}

/**
 * @brief 등록된 프로토콜 핸들러 가져오기
 *
 * @param type 프로토콜 타입
 * @return 프로토콜 인터페이스 포인터 또는 NULL
 */
const s2e_protocol_interface_t* s2e_get_protocol_handler(s2e_protocol_type_t type)
{
    for (uint8_t i = 0; i < protocol_registry.count; i++) {
        if (protocol_registry.handlers[i]->type == type) {
            return protocol_registry.handlers[i];
        }
    }

    printf("[WARN] s2e_get_protocol_handler: No handler for protocol type %d\r\n", type);
    return NULL;
}

/**
 * @brief 프로토콜 처리 함수 실행
 *
 * @param type 실행할 프로토콜 타입
 * @param sock 소켓 번호
 */
void s2e_process_protocol(s2e_protocol_type_t type, uint8_t sock)
{
    const s2e_protocol_interface_t *handler = s2e_get_protocol_handler(type);

    if (handler != NULL && handler->process != NULL) {
        handler->process(sock);
    } else {
        printf("[ERROR] s2e_process_protocol: No handler found for type %d\r\n", type);
    }
}

/**
 * @brief 모든 프로토콜 초기화
 *
 * 등록된 모든 프로토콜의 init 함수를 호출합니다.
 *
 * @return 성공한 프로토콜 개수
 */
int s2e_init_all_protocols(void)
{
    int success_count = 0;

    printf("[INFO] Initializing %d registered protocols...\r\n", protocol_registry.count);

    for (uint8_t i = 0; i < protocol_registry.count; i++) {
        const s2e_protocol_interface_t *handler = protocol_registry.handlers[i];

        if (handler->init != NULL) {
            if (handler->init() == 0) {
                success_count++;
            } else {
                printf("[ERROR] Failed to initialize protocol '%s'\r\n", handler->name);
            }
        } else {
            success_count++; // No init function means success
        }
    }

    protocol_registry.initialized = 1;
    printf("[INFO] %d/%d protocols initialized successfully\r\n",
           success_count, protocol_registry.count);

    return success_count;
}

/**
 * @brief 등록된 프로토콜 목록 출력 (디버그용)
 */
void s2e_list_protocols(void)
{
    printf("\r\n[INFO] Registered Protocols (%d):\r\n", protocol_registry.count);
    printf("======================================\r\n");

    for (uint8_t i = 0; i < protocol_registry.count; i++) {
        const s2e_protocol_interface_t *handler = protocol_registry.handlers[i];
        printf("  [%d] %s (type=%d)\r\n", i, handler->name, handler->type);
    }

    printf("======================================\r\n\r\n");
}
