# OFFICE-015 — F9 회사 계단 테스트 단축키

## 작업 시작

- 날짜 / 작업 ID / 제목: 2026-11-29 / OFFICE-015 / F9로 계단 바로 테스트.
- 담당자: 새누 / Codex.
- 상태: 인계 가능.
- 브랜치 / 시작 커밋: saenu / f4d9599. 기존 회사·학교 수정 보존.
- 확인 자료: docs/TEAM.md, ai-collaboration-rules.md, 공식 기획서 회사 흐름, OFFICE-014. git fetch origin 후 origin/main 062295b의 GIT-20261128-01 및 B-045 확인. 관련 공유 변경 없음.
- 목표: 어느 방에서든 F9로 회사 계단 시작점에 진입하고 재입력으로 초기화한다.
- 수정 범위: main의 개발용 맵 전환, 학교 키 전달, 회사 계단 진입 함수, 전환 검사, 회사 실행 안내.
- 완료 기준: F9 직접 진입·재시작·일시정지 복귀·키 반복 무시, 기존 회사 흐름 회귀 검사.
- 의존 관계: 기존 맵 전환 경로 사용. 공통 공개 인터페이스와 빌드 설정 변경 없음.

## 진행·인계

- 마지막 갱신 / 상태: 2026-11-29 / 구현·자동 검증 완료.
- 변경 내용: F9를 OfficeStairs 개발용 목적지로 연결한 뒤 기존 Office 장면을 실행. 계단과 플레이어 위치·방향·속도·마우스 샘플을 초기화. 이전 회사 소품 상태 보존. 시설관리실은 다시 잠기며 달은 하늘로 돌아간다. 일반 플레이 HUD에는 개발용 키를 추가하지 않음.
- 실제 수정 파일:
  - project_code/Out_of_Scale/main.cpp
  - rooms/office/OfficeRoom.h
  - rooms/school/SchoolPreview.cpp
  - project_code/Out_of_Scale/tests/SchoolTransitionTests.cpp
  - rooms/office/README.md
  - docs/tasks/OFFICE-015.md
- 실행 검증: run-school-transition.ps1 Release 빌드 성공, 36 checks / 0 failures. 실제 키 콜백으로 학교·군대에서 F9, 계단에서 일시정지 후 F9 재시작, GLFW_REPEAT 무시와 초기 상태 확인. 기존 학교·군대 전환도 통과.
- 회사 회귀 검사: run-blockout.ps1 -Configuration Release, 팀 빌드 성공 및 503 checks / 0 failures. 기존 회사·계단·달 흐름 통과.
- 문서 검사: README·기록 UTF-8 및 로컬 링크 확인. git diff --check 공백 오류 없음. 기존 학교 파일 CRLF 경고는 이번 범위 밖.
- 미검증: 사람의 키보드 직접 조작. 숨긴 OpenGL 창과 실제 게임 콜백으로 자동 조작 확인.
- 상대 영향: F9 키만 추가 예약. F1~F4 동작과 군대·내 방 구현 변경 없음. 학교는 기존 PreviewNavigation에 F9 키 전달만 추가.
- 커밋 전 상대 기록: 커밋 미요청. 시작 시 최신 공유 기록 확인.
- 남은 작업: 사용자 F9 직접 테스트.
- 로컬 커밋 / 원격 푸시 / main 통합: 모두 미수행, 요청 없음.

## 날짜별 진행

- 2026-11-29: 계단부터 바로 테스트하고 싶다는 요청. 사용자가 F9로 지정. 한 바퀴 뒤 시설관리실 잠금 해제 규칙은 유지.

## 중요한 AI 활용 사례

- 요청 요약: 회사 앞부분을 생략하는 F9 개발용 바로가기.
- 사람의 검토·수정: 키를 F9로 직접 지정. 구현 결과의 직접 플레이는 미확인.
- 결과 확인: 자동 전환 검사 36개와 회사 회귀 검사 503개 통과.
