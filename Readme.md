# AI Viewer 프로젝트 포트폴리오

## 1. 프로젝트 개요

- AI Viewer는 서버에서 수행되는 AI 추론 결과를 시각화하고 제어하는 클라이언트 뷰어  
- Windows 데스크톱(Qt Widgets) 기반으로 동작
- 로컬 영상 또는 RTSP/HTTP 스트림 표시
- 결과(BBox) 오버레이

### 1.1 핵심 특징

- 영상 뷰어 + 원격 제어 UI 결합
- BBox 오버레이/필터/테이블 동기화 지원
- 연결 상태/지연/프레임/FPS 등 통계 표시
- 로컬 파일 & RTSP/HTTP 스트림 지원 (라이브 스트림은 탐색/스텝 불가)

---

## 2. 프로젝트 목표

![poster](./images/introduction_ai_viewer.png)

### 2.1 실시간 AI 시연을 위한 안정적인 클라이언트 UI 제공 

- 서버에서 추론한 결과를 시각화하고 사용자가 쉽게 확인/제어 가능하게 구성

### 2.2 영상 소스 처리와 결과 표시의 분리 

- Local Video, RTSP/HTTP 스트림을 동일한 Viewport/Overlay 체계로 처리

### 2.3 확장 가능한 구조 

- ConnectionController, PlaybackController, DetectionStore, OverlaySettings, StatsModel 등 기능을 모듈화하여 향후 실제 서버 연동(WebSocket/HTTP 등) 확장에 대비

### 2.4 시연 품질 향상

- Results Table, Log, Stats를 통해 “보여주는 신뢰성” 강화

---

## 3. 프로젝트 활용

### 3-1. 데모/POC(Proof of Concept)

- 로컬 영상 또는 RTSP 스트림을 기반으로 AI 결과 시각화 데모 수행
- 추론 요청/응답 파이프라인은 현재 더미(placeholder)이지만 UI/플로우 검증 가능

### 3-2. 서버 연동 클라이언트 템플릿
- TransportClient 인터페이스를 실제 WebSocket/HTTP 클라이언트로 교체 
- 실서버 연동 클라이언트로 즉시 확장 가능

### 3-3. 분석/검증 도구
- BBox 필터/오버레이, Results Table 동기화
- 추론 결과 검증 및 라벨 확인에 활용 가능

### 3-4. 확장 방향(예시)

- 서버 메시지 프로토콜 구현(실제 추론 응답, 진행 상태, 모델/디바이스 목록)
- 전송 모드(프레임 스트리밍, JPEG 인코딩) 실제화
- RTSP/HTTP 스트림 안정화 및 재연결 로직 추가

---

## 4. 구현 범위 요약

- UI 레이아웃
  - 중앙 Viewport 
  - 우측 Dock(연결/추론/필터)
  - 하단 Dock(Results/Log/Stats)
- 영상 처리
  - Local 파일
  - RTSP/HTTP 스트림 재생
- 오버레이
  - 점수/클래스 필터
  - 라벨 형식
  - 박스 두께
  - 색상 정책
- 결과
  - Results Table
  - Viewport 
  - 선택 동기화
- 로그/통계
  - RTT
  - FPS
  - Frame
  - Resolution
  - 시각화
  - ...


## 5. UI 테스트

- 앱 실행 및 종료

![poster](./images/app_start.png)

- View/Dock/Reset

![poster](./images/view_dock_reset.png)

- Results ↔ Viewport

- Filter/Overlay

- Viewport 줌/패닝

## 6. 동작 테스트

- 라이브 스트림 UI : 스트림 해제도 가능

![poster](./images/live_stream.png)

- 로드 실패 처리 : Youtube 비디오 실패 확인

- 스냅샷 저장 : 동작 확인

- 로컬 비디오 재생

![poster](./images/local_video.png)

- RTSP 재생

![poster](./images/RTSP_video.png)

- 서버 연결

![poster](./images/server_connection.png)

- UI에서 서버 연결

![poster](./images/server_connection_ui.png)

