# OFFICE-POLISH-001 — 회사방 전체 동작과 전환 다듬기

## 작업 시작

- 날짜 / 담당: 2026-11-30 / 김새누.
- 상태: 다듬기 코드 수정 완료, Release·도시 검증 통과. 동시 작업이 합쳐진 Debug 결과는 별도 기록한다. 공유 회사 파일의 추가 편집은 종료했다.
- 브랜치 / 기준: `saenu`, HEAD `5690901`, 최신 공유 `origin/main=a20b819`.
- 확인 문서: `docs/TEAM.md`, `docs/ai-collaboration-rules.md`, 공식 `illusion-escape-game-plan.md` 회사 부분, `OFFICE-029`, `OFFICE-CITY-PUZZLES-001`, `OFFICE-DECOR-001`.
- 목표: 사무실에서 반복 계단·차량·도시 퍼즐까지 급하게 시작하거나 멈추는 시각 동작을 완화한다.
- 담당 범위: 회사 모듈의 방 접근·관리실 문·차량 회전·자동 주행·승하차와 관련 검사. 기존 퍼즐 규칙, 달 굴림 속도·충돌, 실제 계단 및 외관 형태, 타 방과 공용 입력은 유지한다.
- 완료 기준: 전체 자동 조작 회귀 통과, 프레임률별 연속성·정지·도착·일시정지 검사, 숨김 렌더 확인. 사람의 직접 플레이는 별도로 구분한다.
- 기존 변경: 미커밋 학교 파일과 공식 기획서의 기존 변경을 보존한다. 도시 퍼즐 공유 작업은 완료 상태로 확인했다.

## 진행·인계

- 맞은편 방의 각 접근 단계에 가속·감속 곡선을 적용했다. 18회·2.2초/0.85초·최종 1.8m 조건은 유지한다.
- 시설관리실 문은 1.1초 동안 부드럽게 출발하고 정지한다. 렌더와 충돌은 같은 개방값을 쓴다.
- 펜로즈 관찰 끝의 차량 차체 회전이 두 경로 접점에서 튀지 않게 연결했다.
- 도시 첫 퍼즐 이후의 자동 주행은 기존 경로를 거리 기준으로 따라가며, 18초 안에서 가속·감속한다.
- 다리 자동 주행은 출발과 도착에 0.8초 완급을 넣었다. 광고판 진입도 0.8초에 걸쳐 기존 속도로 가속한다. 수동 W/S는 키를 놓으면 즉시 멈추는 규칙을 유지한다.
- 도시 승하차 문은 하차 초반에 열고 탑승 후반에 닫는다. 순간 개폐를 제거했다.
- 실제 수정 파일: `rooms/office/OfficeRoom.h`, `rooms/office/OfficeCorridor.h`, `rooms/office/OfficeCorridorMoon.inc`, `rooms/office/OfficeCarEscape.h`, `rooms/office/OfficeTrafficPuzzle.h`, `rooms/office/OfficeRoadPuzzles.h`, `rooms/office/OfficeRoadDraw.h`, `rooms/office/tests/OfficeBlockoutTests.cpp`, `rooms/office/tests/OfficeTrafficTests.cpp`, `rooms/office/README.md`, `docs/office-room-design.md`, `docs/images/office-polish-boarding.png`, 이 기록.
- 검증:
  - Release 통합 게임 빌드 성공, 회사 전체 1,434 checks / 0 failures (`build/office-polish/release-verified.log`). 의자 업무·커피·시간 반복·다양한 업무·맞은편 방·계단·달·보관함·차량·도시 세 퍼즐·Home·F9 실제 게임 루프 회귀 포함.
  - 도시 독립 검사 9,538 checks / 0 failures (`build/office-polish/city-final2.log`). 기존 차량 차체 9개 표본의 건물·문기둥·골목 충돌 여유를 유지했다.
  - 30/60/144fps에서 접근 단조성·끝점 감속·일시정지, 다리 속도·정확한 다음 위치·문 개폐 연속성 검사. 차량 경로 접점 회전, 자동 주행 구간별 속도 차이, 수동 입력 해제 시 즉시 정지 검사 통과.
  - 최초 검사에서 방 도착 직전 미세한 역방향 움직임 1건을 발견했다. 보간식 전체를 안정적인 double 계산으로 바꾸고 float 변환은 최종 거리에서만 수행해 해소했다. 실패 로그는 이력으로 보존하며 최종 Release 결과는 위의 verified 로그를 기준으로 한다.
  - Debug 게임 빌드 성공. 동시 달 변경이 포함된 전체 결과: 1435 checks, 1 failures (`build/office-polish/debug-verified.log`). 보관함 자동 충돌 신규 검사 실패이며 아래 동시 작업 기록을 참조한다. 다듬기의 프레임률·연속성 검사는 통과했다.
  - 숨김 렌더에서 문이 열리며 시점이 하차 위치로 이동하는 [연속 화면](../images/office-polish-boarding.png)을 확인했다. 조작 불가 중 탑승 안내가 나오는 문제도 수정했다.
  - 관련 문서 UTF-8·새 링크 검사 및 diff 공백 검사 통과. 기존 학교 파일의 LF/CRLF 안내와 main의 미사용 mods 매개 변수 경고는 기존 상태다.
- 미검증: 사람의 직접 조작·미관·청감 평가.
- 다른 담당 영향: 공용 API·타 방·음향 변경 없음.
- 로컬 커밋 / 원격 푸시 / main 통합: 미수행, 요청 없음.

## AI 활용

- 사용자 요청: 회사방 전체를 부드럽게 다듬기.
- AI 작업: 현재 소스와 최신 도시 퍼즐 인계를 확인하고, 급격한 위치·회전·속도 변화에 한정해 조정했다.
- 사람 검토: 최종 결과 미확인.


## 동시 작업 확인 — 2026-11-30

- 최종 Debug 검증 중 별도 작업이 `OfficeMoonPhysics.inc`와 `OfficeBlockoutTests.cpp`에 달의 보관함 자동 접근 및 검사를 추가했다. 이 작업에서 추가한 파일 변경이 아니다.
- 채팅 `게임 스크린샷에 타이틀 화면만 보이는 문제`에서 사용자가 승인한 달 보관함 접근 변경, `게임 실행해 처음부터 플레이`에서 사용자가 요청한 사물별 1회 상호작용 변경을 읽기 전용으로 확인했다.
- 같은 회사 파일의 동시 편집을 피하기 위해 이 작업의 코드·공유 설계 문서 편집을 종료했다. 다른 작업의 변경은 되돌리지 않는다. 본 문서만 마무리한다.
- 이 작업의 검증 시점에는 Release 1,434개·도시 9,538개가 통과했다. 이후 변경이 섞인 Debug 검사에서는 `moon completes a return then rolls into the cabinet without another interaction` 실패가 확인됐다. 최신 전체 상태를 성공으로 기록하지 않는다.
- 상호작용 횟수·규칙을 바꾸는 후속 작업은 이 기록의 당시 18회 설명을 새 규칙으로 갱신할 수 있다. 가속·감속 구현은 `approachSteps`를 참조하므로 고정 18회 계산에 의존하지 않는다.
- 다른 채팅에 메시지 전송, 커밋·푸시는 하지 않았다. 직접 플레이 체감 평가는 미확인이다.

## 2026-11-30 — 기존 작업 보존 커밋
- 사용자 지시로 현재 파일 전체를 보존한다. 겹친 다른 기능도 유지한다.
- 공유 확인: origin/main TEAM 및 origin/yoon778 B-052.
- 이번 검증: Git 변경 범위 확인. 당시 검증은 위 기록을 참고하며 새 실행 검증은 STRUCTURE-001에서 진행한다.
- 로컬 커밋: 이 기록과 함께 저장. 원격 푸시와 main 통합 미수행.
