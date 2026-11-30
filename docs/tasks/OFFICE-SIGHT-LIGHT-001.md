# 시설관리실 출입구 시야와 달 조명 조정

## 작업 시작

- 날짜 / 작업 ID / 담당: 2026-11-30 / OFFICE-SIGHT-LIGHT-001 / 김새누·Codex.
- 상태: 인계 가능. 2026-11-30 구현·자동 검증·화면 비교 완료.
- 브랜치 / 시작 기준: saenu / 5690901. 기존 미커밋 변경 보존.
- 확인한 기획서·기록: 공식 기획서, docs/office-room-design.md 시설관리실·달 항목, OFFICE-MOON-001, OFFICE-PROPS-ONCE-001, GEOMETRY-001. fetch 후 origin/main a20b819, 공유 OFFICE-CITY-PUZZLES-001 및 origin/yoon778 B-052 확인.
- 목표: 문을 열면 시야를 가리는 3F 표지판을 옆 벽으로 옮기고, 달의 눈부심을 줄인다.
- 완료 기준: 출입구 폭 안의 시선이 표지판에 막히지 않고 방 안이 보임. 달은 주변을 비추되 이전보다 어둡고 크레이터가 보임. 기존 문·집기·굴림·귀환 검증 유지.
- 담당 범위: 회사 렌더링·관련 검사·작업 기록. 다른 대화의 Player/메뉴/학교 수정에는 관여하지 않음.

## 진행·인계

- 변경 내용과 이유:
  - 출입구 중앙 z=-6에 있던 3F 표지판 뒷면이 방 안을 가리고 있었다. z=-3.65의 옆 벽에 밀착 배치하고 글자도 함께 이동.
  - 달 주변 조명 1.25→0.45(64% 감소), 번짐 계수 0.32→0.09(약 72% 감소). 달 표면 색도 약간 낮춰 크레이터 대비 유지. 조명 도달 범위 6.5m, 움직임·집기·퍼즐 규칙은 유지.
- 실제 수정 파일:
  - rooms/office/OfficeCorridorDraw.inc
  - rooms/office/OfficeMoonLight.h
  - rooms/office/OfficeCorridorMoon.inc
  - rooms/office/tests/OfficeBlockoutTests.cpp
  - docs/office-room-design.md
  - docs/images/office-facility-clear.png
  - docs/images/office-sight-light-comparison.png
  - docs/tasks/OFFICE-SIGHT-LIGHT-001.md
- 실행한 검증:
  - 통합 게임 Release 빌드 성공. 다른 실행기와 PDB 충돌을 피하려고 기존 검사 스크립트의 IntDir/OutDir만 build/geometry-check로 분리한 복사본 사용.
  - 회사 검사 1,680개 통과. 출입구 중앙·양옆 3개 위치의 깊이 값으로 5m 이상 시야 확보 확인. 벽에 더해지는 빛이 이전 세기의 절반 미만이면서 0은 아닌지 확인. 기존 문·달 집기·굴림·귀환·차량·탈출 검사 유지.
  - 숨긴 창에서 문 앞/문턱, 창문 속 달, 든 달·굴러가는 달 화면 확인. 초기 이동 후 표지판 뒷면과 벽이 같은 평면에 놓인 흔적을 발견해 깊이를 1cm 분리한 뒤 다시 빌드·1,680개 검사·화면 확인.
  - [수정 전후 비교](../images/office-sight-light-comparison.png): 왼쪽 이전, 오른쪽 수정. 위쪽 출입구, 아래쪽 달 조명.
  - [문턱에서 본 관리실](../images/office-facility-clear.png): 사용자 첨부와 유사한 가까운 시점에서 시야 확보 확인.
  - diff 공백 및 문서 링크 검사 통과. 로그 build/office-sight-light/run.log, 상세 build/geometry-check/office-blockout/Release/tests.log. 기존 main.cpp의 미사용 mods 경고는 이번 변경과 무관.
- 미검증: 사용자 직접 플레이 및 선호 밝기 최종 확인.
- 공통 약속 / 협업 영향: 공용 렌더러·입력·물리 인터페이스 변경 없음.
- 커밋 전 확인: 커밋 요청 없음. 새 작업 시작 공유 기록만 확인.
- 남은 작업: 사용자의 실제 플레이 및 밝기 취향 확인. Debug 별도 검증은 미수행.
- 로컬 커밋 / 원격 푸시 / main 통합: 모두 미수행.

## 날짜별 진행·AI 활용

- 2026-11-30: 사용자가 올린 화면에서 시설관리실 출입구를 막는 표지판 뒷면을 확인. 사용자는 달 조명도 너무 밝다고 요청. 위 배치·밝기 조정 후 검증 진행.
- 2026-11-30: 문턱 시야 확보, 표지판과 벽의 깊이 겹침 제거, 달 주변광·번짐 감소 완료. 최종 빌드·회귀 검사·화면 비교 통과.
- 사람의 검토·수정: 최초 문제 화면은 사용자 제공. 수정 결과는 사용자 미확인.

## 2026-11-30 — 기존 작업 보존 커밋
- 사용자 지시로 현재 파일 전체를 보존한다. 겹친 다른 기능도 유지한다.
- 공유 확인: origin/main TEAM 및 origin/yoon778 B-052.
- 이번 검증: Git 변경 범위 확인. 당시 검증은 위 기록을 참고하며 새 실행 검증은 STRUCTURE-001에서 진행한다.
- 로컬 커밋: 이 기록과 함께 저장. 원격 푸시와 main 통합 미수행.
