# OFFICE-CAR-CAMERA-001 — 차량 운전석 시점 개선

## 작업 시작

- 날짜 / 담당: 2026-11-30 / 김새누 담당 회사 작업을 지원하는 Codex.
- 상태: 로컬 구현 및 Release 검증 완료.
- 브랜치 / 시작 기준: `saenu` / `5690901`.
- 확인 문서: `docs/ai-collaboration-rules.md`, `docs/TEAM.md`, `illusion-escape-game-plan.md` 회사 구간, `OFFICE-029`, `OFFICE-POLISH-001`, `OFFICE-CITY-PUZZLES-001`.
- 목표: 착석 후 운전석에서 계단과 도로가 잘 보이게 한다.
- 완료 기준: 기존 승차 동작 유지, 계단 착시 기준점과 도시 퍼즐 통과, 운전석 화면 비교.

## 진행·인계

- 사용자 정정에 따라 직전 변경의 고개 숙이기와 조기 착석을 제거하고 기존 1.2초 카메라 보간을 복원했다. 최초 탑승에서는 완전 암전 상태에서 운전석 구도를 적용한다.
- 운전석에서 수직 시야각을 68도에서 약 72.5도로 넓혔다. 지붕과 기둥은 운전석 렌더에서만 덜 가리도록 그린다. 외부 차량 실루엣과 보행 충돌은 원래 값이다. 도심 승하차 시에는 자리와의 거리에 맞춰 보행 구도로 연결한다.
- 도심 룸미러를 위쪽으로 조금 옮기고 크기를 줄였다. 렌더링, 조준 및 반사 계산에 같은 중심점을 사용한다. 룸미러 조절 중 팔이 화면을 차지하는 범위도 줄였다.
- 실제 수정 파일: `rooms/office/OfficeCarEscape.h`, `rooms/office/OfficeCorridor.h`, `rooms/office/OfficeCorridorDraw.inc`, `rooms/office/OfficeTrafficPuzzle.h`, `rooms/office/OfficeTrafficDraw.h`, `rooms/office/OfficeRoadDraw.h`, `rooms/office/tests/OfficeBlockoutTests.cpp`, `rooms/office/tests/OfficeTrafficTests.cpp`, 이 기록.
- 검증: Release 게임 빌드 성공. 회사 1,732개 및 도시 9,539개 검사 통과. 암전, 펜로즈 정렬과 측면 깊이 차이, 30/60/144fps 차량 시점, 조작으로 통과하는 도시 경로와 백미러 배치를 확인했다. 확대율에 따라 경계 픽셀 반올림이 달라지는 깊이 검사는 인접 픽셀의 실제 표면 깊이도 확인하게 보완했다.
- 숨김 OpenGL 비교 화면: `build/office-blockout/Release/vehicle-driver-view-comparison.png`. 위쪽은 차량 안에서 본 계단이고 아래쪽은 도심이다. 오른쪽이 최종 운전석 시야다.
- 미검증: 사용자 직접 플레이 시 시점 체감. 별도의 실행 창은 열지 않았다.
- 다른 담당 영향: 회사 모듈 내부 카메라·차량 모형·검증 파일만 변경했다. 공용 카메라나 입력 계약 변경 없음.
- 로컬 커밋 / 원격 푸시 / main 통합: 요청 범위 밖으로 미수행.

## 날짜별 진행

- 2026-11-30 — 초기에는 탑승 동작도 변경했다. 사용자가 착석 이후 화면만 요청한 것이라고 설명해 기존 탑승 카메라를 복원하고 운전석 구도만 조정했다.

## AI 활용

- 요청 요약: 승차가 끝난 뒤 운전석에서 보이는 화면 개선.
- 결과 확인: Codex가 수정 전후 렌더를 비교하고 자동 검사했다. 사람의 직접 검토는 미확인이다.

## 2026-11-30 — 기존 작업 보존 커밋
- 사용자 지시로 현재 파일 전체를 보존한다. 겹친 다른 기능도 유지한다.
- 공유 확인: origin/main TEAM 및 origin/yoon778 B-052.
- 이번 검증: Git 변경 범위 확인. 당시 검증은 위 기록을 참고하며 새 실행 검증은 STRUCTURE-001에서 진행한다.
- 로컬 커밋: 이 기록과 함께 저장. 원격 푸시와 main 통합 미수행.
