# OFFICE-DECOR-001 — 통로 수납장 제거와 벽·천장 장식

## 작업 시작

- 날짜 / 담당: 2026-11-30 / 김새누 담당 Codex, 별도 대화.
- 요청: 사진의 낮은 수납장과 상자를 제거하고 계단 전반에 이동을 방해하지 않는 장식을 추가한다.
- 브랜치: `saenu`. AGENTS·TEAM·협업 규칙, OFFICE-027~029 확인. 부모 대화가 차량·관찰 통로 및 검사를 수정 중이므로 기존 파일 수정은 조율하거나 해당 작업 종료 후 진행한다.
- 범위: 낮은 수납장 렌더·충돌·가림 제거, 벽에 밀착한 게시물·환기구·점검 덮개와 천장 배관 추가. 보관함 퍼즐·차량·통로 변경 없음.
- 완료 기준: 수납장 자리에서 플레이어와 달이 막히지 않음, 새 장식이 발판·회전·문·보관함 접근을 침범하지 않음, 세 계단과 반복 층에서 확인.

## 진행·인계

- 상태: 인계 가능. 본대화 OFFICE-029의 완료·idle 확인 후 반영하고 실제 게임 검증 완료. 사용자 화면 평가 대기.
- 새 장식은 벽면에서 최대 약 6mm만 나오거나 천장 높이 3.28m 위에 배치한다. 바닥 물체와 새 충돌체는 추가하지 않는다.
- 실제 수정 파일: `rooms/office/OfficeStairDecor.h`, `rooms/office/OfficeStorage.h`, `rooms/office/OfficeCorridorDraw.inc`, `rooms/office/tests/OfficeStairDecorTests.cpp`, `rooms/office/tests/OfficeBlockoutTests.cpp`, `docs/office-room-design.md`, `docs/images/office-stair-wall-decor.png`, `docs/images/office-cleared-landing.png`, 이 기록.
- 낮은 수납장과 서류 상자 메시를 제거하고 공용 비품 경계 목록에서도 삭제했다. 이 목록을 사용하는 보행·달 충돌·가림에서 동시에 제거된다. 기존 세로 보관함은 유지한다.
- 새 장식은 세 계단마다 게시물 배치와 환기구 위치를 달리하며 같은 반복 층에서는 동일하게 반복한다. 차량·관찰 통로 코드는 보존했다.
- 최초 전체 검사에서 자동 플레이가 늦게 보관함에 도착하는 문제가 드러났다. 검사가 계단 중간에서 달을 먼저 놓아 기존 수납장 반발에 의존하던 경로였다. 실제 목표인 보관함 앞 평지까지 걸어온 뒤 E로 놓도록 검사 경로를 수정했다. 게임의 달 속도·반발·코너 보정은 변경하지 않았다.
- 실제 화면에서 게시판과 시설관리실 잠금 표시가 겹쳐 게시판을 문에서 더 떨어진 벽으로 옮겼다.
- Release·Debug: `rooms/office/tests/run-blockout.ps1 -Configuration Release`, `-Configuration Debug`, 팀 실행파일 빌드 성공 및 각각 **838 checks, 0 failures**. 로그 `build/stair-decor/release.log`, `build/stair-decor/debug.log`. 수납장 전 구간을 지나는 보행과 반대 방향 달 통과를 확인했다. 기존 보관함·반복 계단·차량 탑승·내 방 전환·F9 회귀도 통과했다.
- 숨김 OpenGL 실제 게임 화면: [세 계단의 벽·천장 장식](../images/office-stair-wall-decor.png), [수납장을 제거한 계단참](../images/office-cleared-landing.png). 통로에 새 바닥 물체가 없고 게시물·환기구·배관이 벽과 천장에 놓인 것을 확인했다. 이는 자동 렌더·입력 검사이며 사용자 수동 플레이로 기록하지 않는다.
- 독립 검사 `OfficeStairDecorTests.cpp`: 세 계단의 장식 126개가 벽면 1cm 이내 또는 천장 여유 높이 위에 있음을 검사, **126 clearance checks, 0 failures**. 로컬 실행 배치 `build/stair-decor/clearance.cmd`, 로그 `clearance.log`. 독립 프리뷰 확인 후 실제 게임에서도 화면·보행·달을 확인했다.
- 문서 UTF-8·상대 링크·PNG 형식/크기, 변경 소스 whitespace 검사 통과.
- 사용자 응답: 본대화 작업이 끝난 뒤 반영하도록 지정. 완료 전에는 독립 신규 파일과 `build/stair-decor` 안의 검사용 출력만 준비했고 기존 파일을 수정하지 않았다.
- 사용자 화면 평가: 미확인.
- 공통 API·다른 방 영향 없음. 커밋·푸시·통합 미수행.

## 2026-11-30 — 관리실 상태 표시 제거·벽과 천장 장식 다양화

- 사용자 검토: 기존 장식이 비슷하고 적다는 평가. 관리실 옆 잠금 표시를 없애고 벽·천장 장식을 다양화하되 이동 경로를 비우도록 요청했다.
- 상태: 검증 완료, 인계 가능. 작업 시작 시 본대화 idle 및 OFFICE-029 도시 주행 확장 완료 기록을 확인하고 작업했다. 브랜치 `saenu`, 기존 회사·학교 수정 보존.
- 변경: 관리실의 `잠김/잠금 해제` 벽면 문구와 빨강·초록 표시등을 삭제했다. 관리실 이름, 손잡이, 한 바퀴 후 잠금 해제와 E 조작은 유지한다.
- 장식 구성: 첫 구간은 게시물·시계·배관, 둘째는 분전반·세로 환기구·케이블 트레이, 셋째는 큰 점검 덮개·가로 환기구·천장 점검판을 중심으로 배치했다. 종이 양식, 덮개 손잡이·나사, 배선 고정구, 천장 감지기와 작은 보수 흔적으로 세부 구성을 추가했다. 계단 중간·아래 계단참까지 분산하고 반복 층의 구성은 동일하게 유지한다.
- 안전 범위: 벽 장식은 벽면 약 6mm 이내, 천장 장식은 최소 3.28m 여유 높이. 경사 천장의 배관·트레이·점검판은 실제 경사각으로 회전시킨다. 바닥 물체·새 충돌체 없음. 모든 회전 장식의 8개 꼭짓점으로 경사 바닥과의 여유 높이를 검사한다.
- 실제 수정 파일: `rooms/office/OfficeStairDecor.h`, `rooms/office/OfficeCorridorDraw.inc`, `rooms/office/tests/OfficeStairDecorTests.cpp`, `rooms/office/tests/OfficeBlockoutTests.cpp`, `docs/office-room-design.md`, `docs/images/office-stair-decor-variety.png`, `docs/images/office-stair-decor-middle.png`, 이 기록.
- 검증: 독립 배치 검사 372 checks / 0 failures. 첫 Release 검사 852 checks / 0 failures 후 실제 화면에서 중간 천장 보강 필요성을 확인하고 경사 설비를 추가했다. 최종 Release·Debug 및 새 화면은 아래에 기록한다.
- 다른 담당 영향: 회사 내부 장식과 관련 검사·문서만 변경. 본대화의 도시 주행 확장, 보관함 퍼즐, 달·보행 규칙, 공용 API 변경 없음.
- 사용자 최종 화면·수동 조작 평가 미확인. 로컬 커밋·원격 푸시·main 통합 모두 미수행.
- 검증 중 동시 작업 발견: 본대화가 차량 외부 연출 변경을 새로 시작해 두 번째 통합 실행에서 차량 관련 12개 검사가 실패했다. 장식 배치 372개 검사는 통과했다. 사용자 지정 순서를 지키기 위해 공유 파일 추가 수정과 전체 빌드를 중지하고 본대화 완료를 기다린다. 해당 실패를 장식 변경의 완료 검증으로 사용하지 않는다.

- 최종 검증: 본대화의 새 차량 연출 작업 완료·idle 확인. 장식 최종 수정 이후 빌드된 현재 소스의 Release·Debug 로그를 직접 확인했으며 각각 **856 checks / 0 failures**다. 빌드 로그와 실행파일 시각도 확인했다. 본대화가 실행한 같은 작업 트리의 통합 결과를 재사용했으며 중복 실행하지 않았다. 로그: `build/office-showcase/release.log`, `build/office-showcase/debug.log`, `build/office-blockout/Release/build.log`, `build/office-blockout/Debug/build.log`. 최초 12개 차량 실패는 최종 검증에서 해소됐다.
- 최종 화면: 숨김 OpenGL의 [계단참 세 구간](../images/office-stair-decor-variety.png), [계단 중간 세 구간](../images/office-stair-decor-middle.png). 실제 최종 캡처에서 천장 경사를 따른 설비, 서로 다른 벽 장식, 빈 계단·난간 경로를 확인했다. 관리실 이름과 손잡이는 유지되고 상태 문구·표시등은 없어졌다.
- 문서 UTF-8·상대 링크·PNG 크기/형식 검사 통과. 독립 배치 검사 최종 **372 checks / 0 failures** (`build/stair-decor-v2/clearance.log`). 사용자 직접 플레이·미관 평가는 미확인이다.
- 최종 상태: 완료·인계 가능. 본대화의 외부 연출 변경도 보존했다. 커밋·푸시·통합 미수행.
