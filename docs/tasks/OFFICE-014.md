# OFFICE-014 — 하늘의 달 집기와 반복 계단 굴리기

## 작업 시작

- 날짜 / 작업 ID / 제목: 2026-11-29 / OFFICE-014 / 지도 대신 하늘의 달 사용.
- 담당자: 새누 / Codex.
- 상태: 인계 가능.
- 작업 브랜치 / 시작 기준 커밋: saenu / f4d9599. 기존 회사·학교 로컬 변경 보존.
- 확인한 기획서·관련 작업: illusion-escape-game-plan.md 회사 부분, docs/TEAM.md, ai-collaboration-rules.md, OFFICE-013, 최신 origin/main(062295b)의 GIT-20261128-01 및 B-045. git fetch origin 성공, 회사 범위 중복 없음.
- 목표: 시설관리실 창밖 달을 잡아 계단에서 굴리고 위쪽에서 돌아오는 현상을 확인한다.
- 수정 범위: rooms/office 내부 구현·검사, 회사 기획·안내와 작업 기록.
- 완료 기준: 지도 제거, 수동 문 개방 유지, 달 집기·휴대·굴림·귀환·재집기, 실제 게임 루프와 화면 검증.
- 의존 관계: 기존 PerspectiveCarry.h 공개 함수를 재사용. 공통 인터페이스·군대방·main·Player 수정 없음.

## 진행·인계

- 마지막 갱신일 / 상태: 2026-11-29 / 구현·자동 검증 완료, 사람 플레이 확인 대기.
- 변경 내용과 이유: 일반 공 대신 먼 하늘의 달을 작은 물체로 가져와 굴린다. 사용자 요청으로 지도 아이템·HUD 제거. 시설관리실 창문·밤하늘·달, 계단참 설비 덮개 추가.
- 실제 수정 파일:
  - rooms/office/OfficeCorridor.h
  - rooms/office/OfficeCorridorDraw.inc
  - rooms/office/OfficeCorridorMoon.inc (신규)
  - rooms/office/OfficeCorridorMap.inc (이전 로컬 파일 삭제)
  - rooms/office/tests/OfficeBlockoutTests.cpp
  - rooms/office/README.md
  - docs/office-room-design.md
  - illusion-escape-game-plan.md (회사 관련 부분만)
  - docs/tasks/OFFICE-013.md (후속 링크)
  - docs/tasks/OFFICE-014.md
- 구현: 군대방과 같은 rayBoxDistance/grabRatio로 창문 너머 조준·원근 크기 집기. 상태 Sky/Held/Rolling. 120Hz 고정 시간 간격, 경사 가속·계단참 감속, 표면 회전·작은 튐. 자유 강체 물리가 아닌 계단 경로 기반 굴림.
- 귀환: 다음 층 덮개 안에서 달만 108m 경로·21.6m 높이를 되돌린다. 플레이어 이동·시점 연속 유지. 가려진 달 집기 금지. 달은 다시 잡고 굴릴 수 있다.
- 실행한 검증과 결과: Release와 Debug 모두 팀 빌드 성공, 각각 503 checks / 0 failures. 실제 main/Player/E 콜백으로 회사방부터 달 집기·굴림·귀환까지 통과. 30·60·144fps 동일 경로, 일시정지, 가림 상태 집기 금지, 반복 귀환, 재집기·재굴림, 재입장 초기화 확인.
- 화면: 숨긴 OpenGL 창 캡처로 창밖 달·손앞 달·계단 굴림·귀환 화면 확인. build/office-blockout/{Release,Debug}/35-window-moon.ppm~38-moon-returned.ppm 저장. 1280×720, 2560×1080, 1080×2340 렌더 저장·OpenGL 오류 없음. 사용자 모니터에 창을 띄우지 않는다.
- 미검증 사항: 사람의 직접 플레이 체감·재미. 최종 탈출 조건 미정.
- 공통 약속 / 상대 영향: 변경 없음. 군대방 코드를 읽고 공통 집기 함수만 사용. 최종 회사 완료는 여전히 비활성.
- 커밋 전 상대 기록 확인: 이번 작업 커밋 미요청. 시작 시 최신 공유 기록 확인.
- 문서 검사: 변경 문서 5개 UTF-8·로컬 링크 확인, 변경 파일 후행 공백 확인. git diff --check 오류 없음. 기존 학교 파일 CRLF 경고는 이번 범위 밖.
- 남은 문제 / 다음 작업: 사용자 플레이 검토 및 후속 탈출 설계.
- 로컬 커밋 / 원격 푸시 / main 통합: 모두 미수행, 사용자 요청 없음.

## 날짜별 진행

- 2026-11-29: 사용자가 지도와 일반 공 대신 군대방처럼 하늘의 달 또는 태양을 잡아 굴리도록 요청. 달로 구현. 기존 한 바퀴 후 잠금만 해제하고 E로 직접 여는 규칙 유지.

## 중요한 AI 활용 사례

- 요청 요약: 하늘의 달을 실제로 잡아 계단에서 굴릴 수 있게 한다.
- 사람의 검토·수정: 사용자가 지도·일반 공을 거절하고 천체를 선택. 최종 탈출 조건은 미정.
- 결과 확인: AI 빌드·자동 조작·렌더 검증 통과. 구현 결과에 대한 사람 확인은 미확인.
