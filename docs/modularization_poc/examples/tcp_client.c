/**
 * @file tcp_client.c
 * @brief TCP Client 프로토콜 핸들러 구현 (PoC)
 *
 * 기존 seg.c의 proc_SEG_tcp_client() 함수를 독립적인 모듈로 분리한 예제입니다.
 * 이 파일은 원래 코드에서 TCP Client 관련 로직만 추출한 것입니다.
 */

#include "s2e_protocol.h"
#include "config_accessor.h"

/* W5x00 Ethernet 드라이버 헤더 */
#include "socket.h"
#include "wizchip_conf.h"

/* FreeRTOS 헤더 */
#include "FreeRTOS.h"
#include "task.h"
#include "timers.h"

/* ConfigData 구조체 정의 (실제로는 ConfigData.h에서 가져옴) */
#include "ConfigData.h"

/* 외부 함수 선언 - 이들은 공통 모듈에서 제공되어야 함 */
extern uint8_t get_serial_communation_protocol(void);
extern int check_tcp_connect_exception(void);
extern void process_socket_termination(uint8_t sock, uint16_t delay, uint8_t flag);
extern void data_buffer_flush(void);
extern void ether_to_uart(uint8_t sock);
extern uint32_t e2u_size;
extern uint32_t u2e_size;

/* 타이머 핸들 - 공통 모듈로 이동 예정 */
extern TimerHandle_t seg_inactivity_timer;
extern TimerHandle_t seg_keepalive_timer;
extern uint8_t flag_inactivity;
extern void inactivity_timer_callback(TimerHandle_t xTimer);
extern void keepalive_timer_callback(TimerHandle_t xTimer);

/* 디버그 매크로 */
#ifdef _SEG_DEBUG_
#define PRT_SEG printf
#else
#define PRT_SEG(...)
#endif

/* 상수 정의 */
#define SEG_DISABLE         0
#define SEG_ENABLE          1
#define ON                  1
#define SOCK_TERMINATION_DELAY  100
#define SEG_SERIAL_PROTOCOL_NONE 0
#define ST_CONNECT          2
#define ST_OPEN             1

/**
 * @brief TCP Client 초기화
 *
 * TCP Client 모듈을 초기화합니다.
 *
 * @return 0: 성공, -1: 실패
 */
static int tcp_client_init(void)
{
    PRT_SEG(" > TCP Client Protocol Handler Initialized\r\n");
    return 0;
}

/**
 * @brief TCP Client 정리
 *
 * TCP Client 모듈을 정리합니다.
 *
 * @return 0: 성공
 */
static int tcp_client_deinit(void)
{
    PRT_SEG(" > TCP Client Protocol Handler Deinitialized\r\n");
    return 0;
}

/**
 * @brief TCP Client 프로토콜 처리
 *
 * 기존 seg.c의 proc_SEG_tcp_client() 함수와 동일한 로직입니다.
 * Config Accessor를 통해 설정 데이터에 접근합니다.
 *
 * @param sock 소켓 번호
 */
static void proc_tcp_client(uint8_t sock)
{
    /* Config Accessor를 통해 설정 데이터 가져오기 */
    const config_accessor_t *accessor = config_accessor_get();

    struct __tcp_option *tcp_option = accessor->get_tcp_option();
    struct __network_connection *network_connection = accessor->get_network_connection();
    struct __serial_data_packing *serial_data_packing = accessor->get_serial_data_packing();
    struct __serial_common *serial_common = accessor->get_serial_common();
    struct __serial_command *serial_command = accessor->get_serial_command();

    uint16_t source_port;
    uint8_t destip[4] = {0, };
    uint16_t destport = 0;

    /* Serial communication mode */
    uint8_t serial_mode = get_serial_communation_protocol();

    /* Socket state */
    uint8_t state = getSn_SR(sock);
    int ret;
    uint16_t reg_val;

    switch (state) {
    case SOCK_INIT:
        /* Reconnection delay */
        if (tcp_option->reconnection) {
            vTaskDelay(tcp_option->reconnection);
        }

        /* TCP connect exception checker */
        if (check_tcp_connect_exception() == ON) {
            return;
        }

        /* TCP connect */
        ret = connect(sock, network_connection->remote_ip, network_connection->remote_port);
        if (ret < 0) {
            PRT_SEG(" > SEG:TCP_CLIENT_MODE:ConnectNetwork Err %d\r\n", ret);
            process_socket_termination(sock, SOCK_TERMINATION_DELAY, 0);
            break;
        }
#ifdef _SEG_DEBUG_
        PRT_SEG(" > SEG:TCP_CLIENT_MODE:CLIENT_CONNECTION\r\n");
#endif
        break;

    case SOCK_ESTABLISHED:
        if (getSn_IR(sock) & Sn_IR_CON) {
            /* S2E: TCP client mode initialize after connection established (only once) */

            /* Interrupt clear */
            reg_val = 0x00FF; // except SIK_SENT(send OK) interrupt
            ctlsocket(sock, CS_CLR_INTERRUPT, (void *)&reg_val);

            /* Serial debug message printout */
            if (serial_common->serial_debug_en) {
                getsockopt(sock, SO_DESTIP, &destip);
                getsockopt(sock, SO_DESTPORT, &destport);
                PRT_SEG(" > SEG:CONNECTED TO - %d.%d.%d.%d : %d\r\n",
                        destip[0], destip[1], destip[2], destip[3], destport);
            }

            /* UART Ring buffer clear for non-protocol mode */
            if (serial_mode == SEG_SERIAL_PROTOCOL_NONE) {
                data_buffer_flush();
            }

            /* Inactivity timer setup */
            if (tcp_option->inactivity) {
                flag_inactivity = SEG_DISABLE;
                if (seg_inactivity_timer == NULL) {
                    seg_inactivity_timer = xTimerCreate(
                        "seg_inactivity_timer",
                        pdMS_TO_TICKS(tcp_option->inactivity * 1000),
                        pdFALSE, 0,
                        inactivity_timer_callback
                    );
                }
                xTimerStart(seg_inactivity_timer, 0);
            }

            /* Keepalive timer setup */
            if (tcp_option->keepalive_en) {
                if (seg_keepalive_timer == NULL) {
                    seg_keepalive_timer = xTimerCreate(
                        "seg_keepalive_timer",
                        pdMS_TO_TICKS(tcp_option->keepalive_wait_time),
                        pdFALSE, 0,
                        keepalive_timer_callback
                    );
                } else {
                    if (xTimerIsTimerActive(seg_keepalive_timer) == pdTRUE) {
                        xTimerStop(seg_keepalive_timer, 0);
                    }
                    xTimerChangePeriod(seg_keepalive_timer,
                                     pdMS_TO_TICKS(tcp_option->keepalive_wait_time), 0);
                }
            }

            /* Set device status to CONNECT */
            accessor->set_device_status(ST_CONNECT);
        }
        break;

    case SOCK_CLOSE_WAIT:
        /* Receive remaining packets */
        if (serial_mode == SEG_SERIAL_PROTOCOL_NONE) {
            while (getSn_RX_RSR(sock) || e2u_size) {
                ether_to_uart(sock);
            }
        }
        disconnect(sock);
        break;

    case SOCK_FIN_WAIT:
    case SOCK_CLOSED:
        accessor->set_device_status(ST_OPEN);
        process_socket_termination(sock, SOCK_TERMINATION_DELAY, 0);

        u2e_size = 0;
        e2u_size = 0;
        break;

    default:
        break;
    }
}

/**
 * @brief TCP Client 프로토콜 인터페이스 정의
 *
 * 이 인터페이스는 s2e_register_protocol()을 통해 등록됩니다.
 */
static const s2e_protocol_interface_t tcp_client_interface = {
    .name = "TCP Client",
    .type = S2E_PROTOCOL_TCP_CLIENT,
    .init = tcp_client_init,
    .process = proc_tcp_client,
    .deinit = tcp_client_deinit,
};

/**
 * @brief TCP Client 모듈 등록
 *
 * 이 함수는 애플리케이션 초기화 시 호출되어야 합니다.
 * (예: main()에서 또는 FreeRTOS 태스크 생성 전)
 */
void tcp_client_register(void)
{
    s2e_register_protocol(&tcp_client_interface);
}
