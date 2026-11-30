# OFFICE-PENROSE-BALCONY-001 — 걸어서 보는 펜로즈 계단

## 작업 시작

- 날짜 / 담당: 2026-11-30 / 김새누 담당 회사 작업을 지원하는 Codex.
- 상태: 로컬 구현 및 Release 검증 완료.
- 브랜치 / 시작 기준: `saenu` / `5690901`.
- 확인 문서: `docs/TEAM.md`, `docs/ai-collaboration-rules.md`, `illusion-escape-game-plan.md` 회사 구간, `OFFICE-029`, `OFFICE-CAR-CAMERA-001`, `OFFICE-CITY-PUZZLES-001`.
- 목표: 스탠드로 연 비상문 뒤에서 펜로즈 계단을 정면으로 보고, 스스로 왼쪽으로 걸으며 계단 사이의 깊이 차이를 확인한다. 발코니 끝에서 기존 승차와 도시 퍼즐을 이어간다.

## 진행·인계

- 승차 통로 뒤를 열어 바닥 표식, 관찰 발코니와 낮은 난간을 배치했다. 바닥과 난간의 이동 경계를 맞추고 차량을 통로 왼쪽으로 옮겼다.
- 발코니의 정렬 계산에 차량 연출에서 사용하던 세 계단과 분할 계단참을 재사용한다. 기존 건물 벽에 관찰 구간만 개구부를 냈다. 발코니에서 차지하는 시야와 측면 깊이 차이를 맞추고 전면 가림재를 줄였다. 화면이 바뀌거나 시점이 고정되는 별도 입력 없이 보행으로 관찰한다.
- 관찰 구간에 접근하는 동안 휴대한 스탠드를 시야 아래로 내리며 방향 전환과 승차까지 자유 이동한다. 스탠드의 문 비추기, 달의 반복, 차량 이후 퍼즐은 기존 방식으로 진행한다.
- 수정 파일: `rooms/office/OfficeStairSpace.h`, `rooms/office/OfficeStairBuilding.h`, `rooms/office/OfficeOverlook.h`, `rooms/office/OfficePenroseShowcase.h`, `rooms/office/OfficeCorridor.h`, `rooms/office/OfficeCorridorDraw.inc`, `rooms/office/OfficeCorridorInteraction.inc`, `rooms/office/OfficeMoonPhysics.inc`, `rooms/office/tests/OfficeBlockoutTests.cpp`, `rooms/office/README.md`, `docs/office-room-design.md`, `illusion-escape-game-plan.md`, 이 기록.
- 검증: Release 빌드 성공. 회사 통합 1,746개, 도시 독립 9,539개 전부 통과. 비상문 통과, 바닥 표식 도달, 정면 세 연결부 정렬, 측면 보행과 깊이 차이, 난간 충돌, 차량 승차 및 Home까지 실제 게임 루프 자동 조작을 확인했다. 숨김 OpenGL 프레임에서 계단참이 맞물렸다가 벌어지는 것도 확인했다.
- 화면: `build/office-blockout/Release/penrose-balcony-comparison.png`. 표식에서 바라본 정면과 같은 계단을 왼쪽에서 바라본 캡처다.
- 미검증: 사용자의 직접 플레이 평가.
- 다른 담당 영향: 회사 모듈 안의 보행·렌더에 한정한다. 공용 카메라, 입력과 방 전환 계약은 유지한다.
- 로컬 커밋 / 원격 푸시 / main 통합: 미수행.

## 날짜별 진행

- 2026-11-30 — 기존 외벽이 발코니 정면을 가리는 것을 렌더로 확인하고 관찰 높이의 개구부를 추가했다. 몇 m의 보행으로도 틈이 읽히게 계단실 배치를 조정했다.

### 2026-11-30 시각 개선

- 사용자 요청에 따라 계단 콘크리트를 따뜻하게 밝히고, 주변 복도·천장은 청회색으로 낮춰 정면의 연결부와 측면의 깊이 차이를 강조했다.
- 발코니로 이어지는 통로와 맞은편 계단참에 같은 회녹색 벽 띠를 적용했다. 맞은편에 3F 표지와 시설관리실을 배치했다. 시설관리실 문 각도, 작업등 거치대의 비어 있는 상태, 창의 달빛 색을 현재 플레이 상태에서 읽는다.
- 수정 파일: `rooms/office/OfficePenroseShowcase.h`, `rooms/office/OfficeOverlook.h`, `rooms/office/OfficeCorridorDraw.inc`, 이 기록.
- 렌더 비교: `build/office-blockout/Release/penrose-polish-front.png`, `build/office-blockout/Release/penrose-polish-side.png`.
- 최종 검증: Release 빌드 성공. 회사 1,746개, 도시 9,539개 검사 통과. 실제 렌더로 정면의 계단 연결과 측면 이격, 3F 표지 및 시설관리실이 보이는 것을 확인했다. 사용자 직접 플레이는 미확인이다.

## AI 활용

- 요청: 차량 전용으로 보던 펜로즈 착시를 관찰 발코니에서 보행으로 먼저 보여준다.
- 사람 검토: 구현 전 동선 안을 사용자가 승인했다. 완성 화면의 직접 평가는 미확인이다.

## 2026-11-30 — 기존 작업 보존 커밋
- 사용자 지시로 현재 파일 전체를 보존한다. 겹친 다른 기능도 유지한다.
- 공유 확인: origin/main TEAM 및 origin/yoon778 B-052.
- 이번 검증: Git 변경 범위 확인. 당시 검증은 위 기록을 참고하며 새 실행 검증은 STRUCTURE-001에서 진행한다.
- 로컬 커밋: 이 기록과 함께 저장. 원격 푸시와 main 통합 미수행.
