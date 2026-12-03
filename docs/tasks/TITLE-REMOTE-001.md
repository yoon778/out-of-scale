# TITLE-REMOTE-001 — Chrome 원격 데스크톱 학교 입장 멈춤

## 작업 시작

- 날짜 / 담당 / 상태: 2026-11-30 / 김새누 담당 범위 / 구현 및 호스트 검증 완료.
- 작업 브랜치 / 시작 기준: `saenu` / `5690901`.
- 확인 기록: 공식 기획서의 타이틀, 팀 협업 규칙, [TITLE-001](TITLE-001.md), `origin/main`의 회사 통합 기록, `origin/yoon778`의 B-052. B-052는 빌드 설정과 계단 렌더 작업이다.
- 증상: Chrome 원격 데스크톱에서 타이틀의 게임 시작을 클릭해도 타이틀 화면이 남는다고 사용자가 보고했다. 앞선 로컬 실행에서도 학교 창 제목으로 바뀐 뒤 타이틀이 남는 현상을 관찰했다.
- 완료 기준: 창 포커스가 끊겨도 유효한 프레임버퍼에서 입장이 완료되고, 포커스를 되찾은 플레이어가 교실 조작을 시작할 수 있다. 게임 창은 주 모니터를 채우고 화면 구성 변경에 맞춰 이동한다.

## 진행·인계

- 기존 코드는 창 포커스를 잃으면 입장 루프에서 렌더와 시간 진행을 건너뛰었다. 시작 입력이 처리된 직후부터 포커스를 끊는 회귀 시험에서 수정 전 38개 중 1개가 실패했다.
- 포커스가 없어도 프레임버퍼가 유효하면 입장 화면을 진행한다. 오디오는 포커스가 있을 때만 해당 재생 위치로 동기화한다. 입장 직전에 커서를 가두던 호출을 제거하고, 교실이 준비될 때 플레이 상태에 맞춰 커서를 전환한다.
- 기본 통합 게임은 주 모니터 위치와 해상도에 맞는 테두리 없는 창으로 표시한다. 창을 유지한 채 위치와 크기를 조정하므로 원격 접속 중 모니터 구성 변경에 대응한다.
- 실제 Release 창에서 1번 모니터 전체 크기(1920×1080)와 타이틀 클릭 후 학교 진입을 확인했다. 자동 검사에서는 포커스 손실 중 입장 완료와 일시정지, 포커스 복구 후 Esc 조작 재개를 확인했다.
- 수정 후 학교 전환 검사 42개 통과, 회사 Release 회귀 1,670개 통과. 회사 검사는 최소화한 창의 크기 조정 건너뛰기를 마지막에 추가하기 전에 실행했다. 해당 변경 후 학교 전환 검사와 `play-release.cmd -BuildOnly`를 다시 통과했다. 문서 UTF-8과 diff 공백 검사 통과.
- 검증 한계: Chrome 원격 클라이언트 화면의 실제 영상 전송과 조작은 아직 직접 확인하지 못했다.
- 실제 수정 파일: `project_code/Out_of_Scale/main.cpp`, `project_code/Out_of_Scale/src/core/PauseMenu.cpp`, `project_code/Out_of_Scale/tests/SchoolTransitionTests.cpp`, `rooms/school/SchoolPreview.cpp`, `illusion-escape-game-plan.md`, 이 기록.
- 협업 영향: 통합 게임의 창 모드에 적용한다. 방 전환 인터페이스와 빌드 설정은 기존 경로를 사용한다.
- 로컬 커밋 / 원격 푸시 / main 통합: 미수행.

## AI 활용

- 요청 요약: Chrome 원격 데스크톱에서 타이틀의 게임 시작 클릭 후 플레이할 수 있게 수정.
- 사람 검토: 원격 클라이언트의 수정 후 플레이 결과 미확인.

## 2026-11-30 — 원격 입력 모드 추가

- 사용자 재검증에서 테두리 없는 창만 적용한 빌드도 시작 화면이 멈췄다. 다른 화면을 거친 뒤 일시정지된 교실은 나타났지만 키보드와 마우스 조작이 막혔다.
- GLFW의 Windows 커서 비활성화 모드는 커서를 중앙으로 이동시킨다. Chromium 원격 입력 필터는 호스트의 로컬 입력을 감지하면 원격 입력을 잠시 보류한다. 두 동작의 충돌은 증상과 일치하는 가설이며 원격 클라이언트에서 직접 증명하지 못했다. [GLFW Windows 커서 구현](https://github.com/glfw/glfw/blob/master/src/win32_window.c), [Chromium 원격 입력 필터](https://chromium.googlesource.com/chromium/src/+/refs/heads/main/remoting/host/remote_input_filter.cc).
- `play-remote.cmd` 또는 `play-release.cmd -Remote`는 게임에 `--remote`를 전달한다. 주 모니터 작업 영역 중앙에 크기 조절이 가능한 일반 창을 열고, 화면 크기를 자동으로 덮어쓰지 않는다.
- 원격 모드에서 GLFW 커서 모드를 Normal로 유지한다. 왼쪽 버튼을 누른 채 움직일 때만 시점, 학교 퍼즐 기기, 회사 차량을 돌린다. 버튼을 놓거나 창 포커스가 바뀌면 드래그 상태를 비운다.
- 이번 수정 파일: `play-remote.cmd`, `tools/play-release.ps1`, `project_code/Out_of_Scale/main.cpp`, `project_code/Out_of_Scale/src/core/Player.h`, `project_code/Out_of_Scale/src/core/Player.cpp`, `rooms/school/SchoolPreview.cpp`, `rooms/school/SchoolPreview.h`, `project_code/Out_of_Scale/tests/SchoolTransitionTests.cpp`, 공식 기획서와 이 기록.
- 자동 검증: 학교 전환 및 원격 입력 검사 55개 통과. 기본과 원격의 입장·복구, 학교와 회사의 드래그 동작 및 일반 창 크기 유지 검사를 포함한다.
- 호스트 검증: `play-remote.cmd`로 Release가 원격 창을 여는 것을 확인했다. 타이틀에서 시작 클릭 후 화면 전환, 교실 드래그로 시점 회전, Esc 일시정지와 이어하기 클릭을 실제 창에서 확인했다. 1번 모니터에 교실을 실행해 두었다.
- 미확인: Chrome 원격 데스크톱 클라이언트를 통한 최종 영상과 입력 전달.
- 다른 담당 영향: 원격 모드 조작이 통합 루프를 사용하는 방에 적용된다. 기본 실행의 기존 조작과 프로젝트 빌드 설정은 그대로 사용한다. 커밋·푸시·통합 미수행.

## 2026-11-30 — 기존 작업 보존 커밋
- 사용자 지시로 현재 파일 전체를 보존한다. 겹친 다른 기능도 유지한다.
- 공유 확인: origin/main TEAM 및 origin/yoon778 B-052.
- 이번 검증: Git 변경 범위 확인. 당시 검증은 위 기록을 참고하며 새 실행 검증은 STRUCTURE-001에서 진행한다.
- 로컬 커밋: 이 기록과 함께 저장. 원격 푸시와 main 통합 미수행.
