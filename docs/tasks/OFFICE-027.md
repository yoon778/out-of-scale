# OFFICE-027 — 보관함 외곽만 열리도록 그림판 축소

## 작업 시작

- 날짜 / 담당: 2026-11-29 / 김새누 담당 Codex, 별도 대화의 명시적 수정 요청.
- 브랜치: `saenu`. 기존 미커밋 변경을 보존한다. 공유 기록 GIT-20261128-01과 OFFICE-025·026, TEAM·협업 규칙·공식 회사 기획 확인.
- 요청: 주변 벽을 고정하고 보관함 크기만 얇아져 열리게 한다. 처음에는 조금만 벌어지게 한다.
- 범위: 회사 그림판 크기·고정 벽·힌지·탭·관련 충돌과 검사. 부모 대화는 확인 시 idle이며 OFFICE-026은 코드 변경 없는 제안이다. 후속 퍼즐은 구현하지 않는다.
- 완료 기준: 초록 벽 띠가 움직이지 않음, 보관함 외곽에서만 개방, 좁은 초기 틈에서도 옆 탭 E 조작 가능, 통로 보행·달·F9 회귀 통과.

## 진행·인계

- 상태: 인계 가능. 구현·빌드·자동 조작·화면 검증 완료. 수정본 사용자 확인 대기.
- 판을 2.6×2.65m에서 1.72×2.2m로 축소. 양옆과 상단을 실제 고정 벽으로 채우고 이동 판에 그리던 벽색·초록 띠를 제거했다.
- 판 옆면은 중립적인 벽색으로 칠하고 나무는 뒷면에만 남겼다. 지지대·경첩·당김 탭도 축소한 판에 맞췄다.
- 초기 각도 5도에서 2.5도로 축소하고 흔들림도 줄였다. 얕은 뒷면 탭을 새 가장자리에 배치해 작은 틈에서 옆으로 접근할 수 있게 했다.
- 입구 폭과 높이, 플레이어·달 충돌 및 탭 가림을 새 고정 벽과 일치시켰다. 입체 보관함의 0.45초 평탄화와 E로 최대 88도 여는 흐름은 유지한다.
- 수정 파일: `rooms/office/OfficePaintedPanel.inc`, `rooms/office/OfficeCorridor.h`, `rooms/office/OfficeMoonPhysics.inc`, `rooms/office/tests/OfficeBlockoutTests.cpp`, `docs/office-painted-panel-design.md`, `docs/office-room-design.md`, `illusion-escape-game-plan.md`의 회사 설명 한 문단, `docs/images/office-cabinet-only-opening.png`, 이 기록.
- `rooms/office/tests/run-blockout.ps1 -Configuration Release`, `-Configuration Debug`: 팀 실행파일 빌드 성공, 각각 **728 checks, 0 failures**. 판이 짧아져 회전 충돌 검사 장애물 위치를 실제 새 회전 범위로 옮겼다. 로그는 `build/panel-outline/release.log`, `build/panel-outline/debug.log`.
- 초기 검사에서 탭 가림 실패와 그로 인한 탈출 실패를 발견했다. 벽 가림 영역을 실제 벽면에 맞추고, 판 내부와 겹치던 탭을 뒷면 바깥으로 1cm 옮겨 수정했다. 정면·벽 너머 탭 조작 차단 검사는 그대로 통과했다.
- 숨김 OpenGL의 충돌 후 정면·옆면·완전 개방을 확인했다. [작은 초기 틈과 개방 화면](../images/office-cabinet-only-opening.png). 큰 벽 조각과 움직이는 초록 띠가 사라졌으며 E로 열어 실제 통로를 걸어 내 방에 도달한다.
- 미검증: 최종 화면에 대한 사용자 평가.
- 문서 UTF-8·상대 링크·PNG 형식과 크기, 변경 코드와 공식 기획서의 whitespace 검사 통과. 실제 E/WASD 탈출·가림·30/60/144fps 정착·F9 초기화를 자동 입력으로 확인했으며 수동 플레이로 기록하지 않는다.
- 상대 영향: 회사 내부 구현만 변경. 공유 API·입력·다른 방 변경 없음. OFFICE-026 제안은 보존.
- 로컬 커밋 / 원격 푸시 / main 통합: 요청 없어 미수행.

## AI 활용과 사람 검토

- 사용자가 캡처의 큰 벽 조각과 긴 갈색 단면을 지적하고, 주변 벽 고정·보관함 크기 개방·작은 초기 틈을 명시적으로 요청했다.
- 수정본의 사용자 직접 검토는 미확인.
