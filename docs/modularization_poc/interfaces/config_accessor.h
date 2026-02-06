/**
 * @file config_accessor.h
 * @brief 설정 데이터 접근 인터페이스
 *
 * Configuration과 S2E 모듈 간의 순환 의존성을 해결하기 위한 인터페이스입니다.
 * 각 프로토콜 모듈은 이 인터페이스를 통해서만 설정 데이터에 접근합니다.
 */

#ifndef __CONFIG_ACCESSOR_H__
#define __CONFIG_ACCESSOR_H__

#include <stdint.h>

/* Forward declarations - 실제 구조체는 ConfigData.h에 정의 */
struct __tcp_option;
struct __network_connection;
struct __serial_data_packing;
struct __serial_common;
struct __serial_command;
struct __serial_option;
struct __mqtt_option;
struct __network_option;

/**
 * @brief Configuration Accessor 인터페이스
 *
 * 각 설정 항목에 대한 getter/setter 함수 포인터를 제공합니다.
 * 이를 통해 직접 DevConfig에 접근하지 않고도 설정을 읽고 쓸 수 있습니다.
 */
typedef struct {
    /* TCP 옵션 접근 */
    struct __tcp_option* (*get_tcp_option)(void);

    /* Network 연결 설정 접근 */
    struct __network_connection* (*get_network_connection)(void);

    /* Serial 데이터 패킹 설정 */
    struct __serial_data_packing* (*get_serial_data_packing)(void);

    /* Serial 공통 설정 */
    struct __serial_common* (*get_serial_common)(void);

    /* Serial 커맨드 설정 */
    struct __serial_command* (*get_serial_command)(void);

    /* Serial 옵션 (Modbus용) */
    struct __serial_option* (*get_serial_option)(void);

    /* MQTT 옵션 */
    struct __mqtt_option* (*get_mqtt_option)(void);

    /* Network 옵션 */
    struct __network_option* (*get_network_option)(void);

    /* Working mode 설정 */
    uint8_t (*get_working_mode)(void);
    void (*set_working_mode)(uint8_t mode);

    /* Device status 설정 */
    uint8_t (*get_device_status)(void);
    void (*set_device_status)(uint8_t status);

} config_accessor_t;

/**
 * @brief Configuration Accessor 초기화
 *
 * 애플리케이션 시작 시 한 번 호출하여 accessor를 초기화합니다.
 *
 * @return 초기화된 accessor 포인터
 */
const config_accessor_t* config_accessor_init(void);

/**
 * @brief Configuration Accessor 가져오기
 *
 * @return 현재 등록된 accessor 포인터
 */
const config_accessor_t* config_accessor_get(void);

#endif // __CONFIG_ACCESSOR_H__
