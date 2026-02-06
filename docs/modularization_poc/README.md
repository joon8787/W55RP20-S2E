# W55RP20 S2E 펌웨어 모듈화 PoC

이 디렉토리는 W55RP20 Serial to Ethernet 펌웨어의 모듈화 작업을 위한 **PoC (Proof of Concept)** 패키지입니다.

## 📦 패키지 구성

```
modularization_poc/
├── README.md                       # 이 파일
├── 업무지원_요청서.md                # 경영진/관리자용 문서
├── 모듈화_구조_가이드.md             # 개발자용 상세 가이드
├── interfaces/                     # 인터페이스 헤더 예제
│   ├── s2e_protocol.h             # 프로토콜 핸들러 인터페이스
│   └── config_accessor.h          # 설정 접근 인터페이스
└── examples/                      # 예제 코드
    ├── tcp_client.c               # TCP Client 분리 예제
    ├── protocol_registry.c        # 프로토콜 레지스트리 구현
    └── CMakeLists.txt.example     # 빌드 시스템 예제
```

## 🎯 목적

현재 모놀리식 구조의 S2E 펌웨어를 **기능별 독립 모듈**로 분리하여:

1. ✅ **개발 효율성 향상**: 기능별 독립 개발 및 테스트
2. ✅ **유지보수 비용 절감**: 버그 격리 및 빠른 수정
3. ✅ **고객 맞춤화 용이**: 필요한 기능만 선택적 제공
4. ✅ **코드 품질 향상**: 모듈 간 의존성 명확화

## 📚 문서 가이드

### 1. 업무 지원 요청서 ([업무지원_요청서.md](./업무지원_요청서.md))

**대상**: 팀 리더, 매니저, CTO

**내용**:
- 현재 문제점 및 비즈니스 영향
- 제안 솔루션 및 예상 효과
- 소요 리소스 및 일정 (8주)
- ROI 분석 및 리스크 관리

**사용 방법**:
1. 문서 검토 후 필요 시 수정
2. 관련 부서에 공유
3. 승인 획득 후 작업 시작

### 2. 모듈화 구조 가이드 ([모듈화_구조_가이드.md](./모듈화_구조_가이드.md))

**대상**: 개발자, 아키텍트

**내용**:
- 현재 구조 상세 분석
- 목표 아키텍처 설계
- 단계별 작업 지침 (Phase 1-4)
- 코드 예제 및 체크리스트
- FAQ 및 트러블슈팅

**사용 방법**:
1. Phase 1부터 순차적으로 진행
2. 각 Phase 완료 후 체크리스트 확인
3. 예제 코드를 참고하여 구현

## 🚀 빠른 시작

### Step 1: PoC 검증

PoC 예제 코드를 검토하여 기술적 타당성을 확인합니다.

```bash
# 인터페이스 헤더 확인
cat interfaces/s2e_protocol.h
cat interfaces/config_accessor.h

# TCP 분리 예제 확인
cat examples/tcp_client.c

# 빌드 시스템 예제 확인
cat examples/CMakeLists.txt.example
```

### Step 2: 업무 지원 요청

[업무지원_요청서.md](./업무지원_요청서.md)를 리더/매니저에게 제출합니다.

**체크리스트**:
- [ ] 문서 검토 완료
- [ ] 필요 시 내용 수정 (일정, 인력 등)
- [ ] 관련 부서에 공유
- [ ] 승인 획득

### Step 3: 개발 시작

승인 후 [모듈화_구조_가이드.md](./모듈화_구조_가이드.md)에 따라 개발을 시작합니다.

**Phase 1 (2주)**: 기반 작업
- [ ] 인터페이스 계층 생성
- [ ] 순환 의존성 제거
- [ ] Config Accessor 구현

**Phase 2 (3주)**: 프로토콜 분리
- [ ] TCP 모듈 분리
- [ ] MQTT 모듈 분리
- [ ] Modbus 모듈 정리
- [ ] SSL/TLS 모듈 분리

**Phase 3 (2주)**: 빌드 시스템
- [ ] CMake 재구성
- [ ] 조건부 컴파일 구현
- [ ] 통합 테스트

**Phase 4 (1주)**: 안정화
- [ ] 회귀 테스트
- [ ] 성능 검증
- [ ] 문서화

## 💡 핵심 아이디어

### 현재 구조 문제점

```
seg.c (2,347줄)
├── proc_SEG_tcp_client()      // TCP
├── proc_SEG_tcp_server()      // TCP
├── proc_SEG_udp()             // UDP
├── proc_SEG_mqtt_client()     // MQTT
├── proc_SEG_mqtts_client()    // MQTTS
└── proc_SEG_tcp_client_over_tls()  // SSL/TLS

▼ 문제점:
- 한 파일에 모든 프로토콜
- 순환 의존성 존재
- 선택적 컴파일 불가
```

### 개선된 구조

```
features/
├── s2e_tcp/
│   ├── tcp_client.c           // TCP Client만
│   ├── tcp_server.c           // TCP Server만
│   └── udp_handler.c          // UDP만
├── s2e_mqtt/
│   ├── mqtt_client.c          // MQTT만
│   └── mqtts_client.c         // MQTTS만
└── s2e_ssl/
    └── tcp_tls.c              // SSL/TLS만

▼ 장점:
✅ 기능별 독립 모듈
✅ 순환 의존성 제거
✅ 선택적 컴파일 가능
✅ 독립 테스트 가능
```

### 인터페이스 기반 설계

```c
// 1. 프로토콜 인터페이스 정의
typedef struct {
    const char *name;
    s2e_protocol_type_t type;
    s2e_protocol_init_t init;
    s2e_protocol_handler_t process;
    s2e_protocol_deinit_t deinit;
} s2e_protocol_interface_t;

// 2. 각 모듈이 인터페이스 구현
static const s2e_protocol_interface_t tcp_client_interface = {
    .name = "TCP Client",
    .type = S2E_PROTOCOL_TCP_CLIENT,
    .process = proc_tcp_client,
};

// 3. 등록
void tcp_client_register(void) {
    s2e_register_protocol(&tcp_client_interface);
}

// 4. 사용
s2e_process_protocol(S2E_PROTOCOL_TCP_CLIENT, sock);
```

## 📊 예상 효과

### 정량적 효과

| 항목 | 현재 | 모듈화 후 | 개선율 |
|------|------|----------|--------|
| 펌웨어 크기 (TCP only) | ~2MB | ~800KB | **-60%** |
| 빌드 시간 (TCP only) | ~5분 | ~2분 | **-60%** |
| 코드 리뷰 시간 | ~3시간 | ~1시간 | **-67%** |
| 기능 추가 시간 | 2-3주 | 1주 | **-50%** |

### 정성적 효과

- ✅ 기능별 독립 개발 → 팀 협업 효율 증대
- ✅ 모듈별 단위 테스트 → 품질 향상
- ✅ 고객 맞춤형 펌웨어 제공 가능
- ✅ 라이선스 비용 절감

## 🛠️ 기술 스택

- **언어**: C11
- **빌드 시스템**: CMake 3.12+
- **RTOS**: FreeRTOS
- **테스트**: Unity Test Framework
- **하드웨어**: W55RP20 (RP2040 + W5500)

## 📝 작업 로드맵

```
Week 1-2:  Phase 1 - 기반 작업
           ├── 인터페이스 설계
           ├── 순환 의존성 제거
           └── PoC 검증

Week 3-5:  Phase 2 - 프로토콜 분리
           ├── TCP/UDP 분리
           ├── MQTT 분리
           └── Modbus/SSL 정리

Week 6-7:  Phase 3 - 빌드 시스템
           ├── CMake 재구성
           ├── 조건부 컴파일
           └── 통합 테스트

Week 8:    Phase 4 - 안정화
           ├── 회귀 테스트
           ├── 성능 검증
           └── 문서화 완료
```

## ❓ FAQ

### Q: 기존 펌웨어와 호환되나요?
**A**: 네, 모든 기능을 켜고 빌드하면 기존과 100% 동일합니다.

### Q: 빌드 방법이 복잡해지지 않나요?
**A**: 오히려 간단해집니다.
```bash
# TCP만 필요한 경우
cmake -B build -DFEATURE_TCP=ON -DFEATURE_MQTT=OFF

# 모든 기능 (기본값)
cmake -B build
```

### Q: 성능이 저하되나요?
**A**: 거의 없습니다. 함수 포인터 호출 오버헤드는 <1%입니다.

### Q: 얼마나 걸리나요?
**A**: 총 8주 (2개월) 예상, 개발자 2-3명 투입 필요합니다.

## 🔗 관련 링크

- **업무 지원 요청서**: [업무지원_요청서.md](./업무지원_요청서.md)
- **개발 가이드**: [모듈화_구조_가이드.md](./모듈화_구조_가이드.md)
- **예제 코드**: [examples/](./examples/)
- **인터페이스 정의**: [interfaces/](./interfaces/)

## 📧 문의

궁금한 점이나 피드백은 담당자에게 연락 주세요.

---

**작성일**: 2026-02-06
**버전**: 1.0
**상태**: PoC 완료, 검토 대기 중
