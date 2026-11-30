# OFFICE-028 — 달의 계단 코너 회전 보정

## 작업 시작

- 날짜 / 담당: 2026-11-29 / 김새누 / saenu / 시작 로컬 커밋 f4d9599.
- 상태: 구현·자동 검증 완료, 인계 가능.
- 공유 기준: origin/main b5155ff, origin/yoon778 62b1251. fetch 후 공유 AGENTS/TEAM/TITLE-001/B-048 및 현재 회사 기획·OFFICE-018·019·026·027 확인. 회사 담당 범위와 겹치는 상대 작업 없음.
- 사용자 요청: 달이 한 번에 굴러가지 않는다고 지적한 뒤, 문제를 코너를 혼자 못 도는 것으로 좁혔다. 코너만 보정하고 기존 직선 굴림과 속도는 유지한다.
- 범위: 회사 달의 계단참 회전 보정, 해당 자동 검사·안내·기획. 공용 Player/렌더러/빌드 API와 타 방은 수정하지 않는다. 이전 계단실 축소·보관함·달빛·F9·Shift 변경 보존.
- 완료 기준: 세 코너에서 내려온 달이 다음 계단에 도달한다. 조준한 직선 궤적·속도 상한 6m/s·벽/난간/가구 반사·보관함에 직접 굴려 맞히기·평지 정지/재집기·프레임 속도 독립성 유지. 위치 순간이동이나 경로 고정 없음.
- 검증 계획: 코너별 3개 출발 위치로 수정 전 재현 후 집중 검사, Release/Debug 전체 검사와 실제 입력 흐름 확인. 물리 로그로 경로·속도를 확인한다. 직접 조작감 평가는 사용자 확인 대기.

## 진행·인계

- 수정 예정 파일: rooms/office/OfficeCorridor.h, OfficeCorridorMoon.inc, OfficeMoonPhysics.inc, tests/OfficeBlockoutTests.cpp, rooms/office/README.md, docs/office-room-design.md, illusion-escape-game-plan.md, 이 기록.
- 공통 약속 변경 / 상대 담당 영향: 없음.
- 로컬 커밋 / 원격 푸시 / main 통합: 미수행. 사용자 요청 없음.


## 2026-11-29 구현·집중 검증

- 수정 전 재현: 세 코너 × 출발 옆 위치 -0.6/0/+0.6m의 9개 경우 중 4개가 12초 내 다음 계단에 도달하지 못했다. `build/office-corner/before.log`: 543 checks, 4 failures. 기존 다른 검사는 통과.
- 실제 변경: 하행 계단에서 굴러온 달만 다음 코너 보정을 예약한다. 코너 6m 전의 평평한 계단참에서 진입 위치를 향하고, 코너 앞에서 다음 계단 방향으로 최대 2.4rad/s의 연속 회전 보정을 적용한다. 속력을 늘리거나 위치를 지정 경로로 옮기지 않는다. 계단참 진입 전의 가속·마찰·중력·속도 상한·반발 수치는 그대로다.
- 첫 코너의 안쪽 수납장에 걸리던 경우는 진입을 수납장 바깥쪽으로 유도해 해결했다. 수납장/그림판/벽 충돌은 우회하거나 제거하지 않는다. 다음 직선 통로에 진입하면 보정을 해제한다. 새로 놓을 때 보정 상태를 초기화하므로 보관함 앞에서 직접 굴리는 퍼즐은 기존대로다.
- 코너를 잘 돌면서 가까이 따라가는 달이 설비 덮개 뒤에서 귀환할 수 있는 회귀를 발견했다. 4m 이내 플레이어가 있으면 귀환을 미루도록 가드했다. 기존 양쪽 층 가림 검사도 유지한다.
- 집중 검사: `build/office-corner/focus2.log` **550 checks, 0 failures**. 9개 출발 위치 모두 다음 계단 도달, 한 번 놓아 세 코너·반복 귀환 통과. 최대 수평 속도 6m/s와 연속 위치 이동 확인. 기존 보관함 직접 충돌·약한 접촉·가구/난간 반사·평지 정지/회수·30/60/144fps 위치 일치·근거리 귀환 보류도 통과.
- 로컬 진단 `build/office-corner/CornerProbe.cpp`, `probe3.log`에서 첫 코너 진입/회전/이탈 위치와 속도를 기록했다. [코너 진입·회전·이탈 화면](../images/office-moon-corner-turn.png)은 동일한 실제 계단 카메라에서 0.5초 간격으로 캡처했다.
- 검증 환경: 같은 임시 폴더를 사용하는 별도 빌드와 겹쳐 PDB 잠금 및 객체 누락이 발생했다. 다른 작업을 중단하지 않고 `build/office-corner/obj/Release`와 `bin/Release`로 분리해 빌드했다. 같은 작업 폴더에 추가된 SCREENSHOT-001 기록을 읽고, 공용 코드 수정 없이 회사 검사 스크립트의 링크 객체 목록에 Screenshot만 추가했다. 별도 작업의 파일 변경은 보존했다.
- 추가 수정 파일: `rooms/office/tests/run-blockout.ps1`(현재 공용 캡처 객체 링크), `docs/office-painted-panel-design.md`(코너 보정과 보관함 직접 조준의 구분), `docs/images/office-moon-corner-turn.png`.
- Debug/Release 전체 빌드 및 통합 실제 입력 흐름 검사 진행 중. 사용자 직접 조작감은 미확인.

- Release 일반 실행 경로 빌드와 전체 검사: **812 checks, 0 failures** (`build/office-corner/release-final.log`). Debug 일반 경로는 현재 EXE의 파일 잠금으로 링크 실패했다. 실행 중인 게임이나 다른 빌드를 종료하지 않고 Debug도 전용 출력/중간 폴더로 분리해 검증한다. 일반 Release 실행파일은 갱신됐다.

- 소스/문서 10개 UTF-8·줄 끝 공백·중간 BOM·상대 링크 검사 통과. 회사 검사 PowerShell 구문 검사 통과. 코너 비교 PNG 1920×400을 직접 열어 달이 가구 앞을 지나 다음 통로로 나가는 것을 확인했다. 직접 플레이 감각이나 동영상 검수까지 완료했다고 주장하지 않는다.


## 최종 검증·인계

- Release: 일반 팀 실행파일 빌드 성공 및 전체 **812 checks, 0 failures**. 로그 `build/office-corner/release-final.log`. 실행 파일 `project_code/Out_of_Scale/x64/Release/Out_of_Scale.exe` 갱신.
- Debug: 기본 출력의 EXE 잠금을 피한 별도 경로 빌드 성공 및 전체 **812 checks, 0 failures**. 로그 `build/office-corner/isolated-debug-build.log`, `debug-tests.log`. 실행 파일 `build/office-corner/bin/Debug/Out_of_Scale.exe`. 도구 연결 재시작으로 중간 빌드가 끊겼으나 다시 실행해 최종 성공을 확인했다. 기본 Debug EXE는 이 작업에서 교체하지 않았다.
- 집중 검사 550개, 전체 검사 구성별 812개 모두 통과. 세 코너 × 세 출발 위치 9/9, 한 번 놓고 세 코너 통과 및 반복 귀환, 기존 직선 궤적/속도 상한/난간/가구/보관함/회수/프레임 속도 일치 확인. 실제 E/WASD 입력으로 회사 출구부터 계단·보관함·관찰 통로·Home·F9 초기화 흐름도 통과.
- 화면 확인: 숨김 OpenGL 창에서 같은 카메라의 코너 진입·회전·이탈 캡처 3장을 직접 확인했다. 사용자 직접 조작감과 실시간 동영상 평가는 미확인. 수정된 게임을 확인할 때 기존 실행을 닫고 Release를 다시 실행한 뒤 F9 사용.
- 기존 변경 보존: OFFICE-026/027 및 같은 폴더의 SCREENSHOT-001 작업 유지. 공용 API·다른 방 소스 변경 없음. 회사 검사 스크립트는 현재 공용 Screenshot 객체를 링크하도록 보완.
- 실제 수정 파일: `rooms/office/OfficeCorridor.h`, `OfficeCorridorMoon.inc`, `OfficeMoonPhysics.inc`, `tests/OfficeBlockoutTests.cpp`, `tests/run-blockout.ps1`, `rooms/office/README.md`, `docs/office-room-design.md`, `docs/office-painted-panel-design.md`, `illusion-escape-game-plan.md`, `docs/images/office-moon-corner-turn.png`, 이 기록.
- 남은 작업: 사람의 코너 회전 조작감 확인. 구현/자동 검사에서 남은 실패 없음.
- 로컬 커밋 / 원격 푸시 / main 통합: 모두 미수행. 사용자 요청 없음.
