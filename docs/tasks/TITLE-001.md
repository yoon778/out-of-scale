# TITLE-001 — 첫 실행 타이틀

## 작업 시작

- 2026-11-29 / 김새누 담당 AI / `saenu` / 시작 커밋 `f4d9599`.
- 요청과 목표는 기본 실행에서 타이틀을 먼저 보여 주고 시작을 선택하면 학교에 입장시키는 것이다.
- AGENTS, 협업 규칙, TEAM, 공식 기획서의 게임 소개와 실행 절차, SCHOOL-018, OFFICE-022, 공유 브랜치의 GIT-20261128-01을 확인했다.
- 수정 범위는 팀 실행 진입점, 메뉴 표시·입력, 공식 기획서의 실행 설명이다. 기존 학교·회사 작업과 공유 브랜치의 군대·내 방 작업을 보존한다.
- 완료 기준은 실제 실행에서 타이틀 대기, 키보드·마우스 시작, 학교 진입, 타이틀 종료, 테스트방 직접 실행을 확인하는 것이다.

## 진행·인계

- 2026-11-29 구현·검증 완료. 기존 공식 제목 ‘나가도 되나요?’와 원근 계단·열린 문을 한 화면에 배치했다.
- 기본 실행은 시작 입력까지 타이틀에서 대기한다. Enter와 시작 버튼 클릭은 학교로 진입하고 Esc는 게임을 종료한다. 개발용 테스트방 직접 실행은 기존 동작을 유지한다.
- 수정 파일은 `project_code/Out_of_Scale/main.cpp`, `project_code/Out_of_Scale/src/core/PauseMenu.h`, `project_code/Out_of_Scale/src/core/PauseMenu.cpp`, `illusion-escape-game-plan.md`, `docs/tasks/TITLE-001.md`다.
- 팀 Release x64 빌드 성공. 실제 실행 파일을 네 번 띄워 Enter 시작, 버튼 클릭 시작, Esc 종료, `--test-room` 직접 실행을 확인했다. 타이틀에서 F2와 버튼 밖 클릭은 학교를 열지 않았고, 학교 입장 후 F2로 생활관에 진입했다.
- 기본 실행 타이틀 캡처를 확인했다. 전체화면의 Windows 캡처가 전환 직전 화면을 반환해, 같은 게임 코드에 캡처만 추가한 검증 실행 파일에서 학교 진입 후 네 번째 OpenGL 프레임을 읽어 교실·HUD를 확인했다. 로컬 확인 자료는 `build/title-001/title.png`와 `build/title-001/school.png`에 있다.
- 학교 전환 회귀 검사 36개 통과. 사람의 타이틀 디자인 검토와 다른 모니터에서의 직접 플레이는 미확인이다.
- 인계 시 공용 진입점의 타이틀 호출을 보존한다. 방 API와 빌드 설정 변경은 없다. 현재 공유 기준은 `origin/main` 및 `origin/yoon778`의 `062295b`다.
- 로컬 커밋·원격 푸시·main 통합은 미수행이다.

## 2026-11-29 — 선택한 ‘심야의 복도’ 시안 적용

- 사용자가 미리보기 네 장 중 2번을 선택했다. 해당 PNG를 게임 자산으로 저장하고 Release·Debug 빌드에서 실행 파일 옆 assets 폴더로 복사하도록 연결했다.
- 제목과 메뉴 글씨, 천장의 문, 복도 끝 출구는 선택한 시안을 사용한다. 이미지에 있던 민트색 마름모는 그 자리에 바닥을 복원하고 런타임에 그려 선택 항목을 따라 움직이게 했다.
- 클릭과 ↑·↓·Tab으로 선택하고 Enter로 실행한다. 게임 시작은 학교에 입장하고 종료와 Esc는 프로그램을 닫는다.
- 이번 변경 파일은 `project_code/Out_of_Scale/assets/title-night-corridor.png`, `project_code/Out_of_Scale/src/core/PauseMenu.cpp`, `project_code/Out_of_Scale/src/core/PauseMenu.h`, `project_code/Out_of_Scale/Out_of_Scale.vcxproj`, `illusion-escape-game-plan.md`, 이 기록이다.
- Release x64 빌드 및 기본 실행 화면 캡처 확인. 키보드·마우스로 시작과 종료, Esc, 테스트방 직접 실행을 검사했다. 시작 후 학교에서 F2로 생활관에 입장했고, 기존 학교 전환 검사 36개가 통과했다. 별도 OpenGL 확인에서는 Tab 전후 두 위치의 픽셀을 읽어 선택 표시가 하나만 남는 것을 확인했다.
- 디자인 선택은 사용자 확인 완료. 적용본에 대한 사용자 직접 플레이, 별도 Debug 실행은 미확인이다. 배포 시 실행 파일과 함께 assets 폴더를 포함한다. 커밋·푸시·main 통합은 미수행이다.

## 2026-11-29 — 심야 복도에서 교실로 이어지는 첫 입장 연출

- 사용자 요청에 따라 시작을 선택하면 타이틀 글씨와 마름모가 흐려지고, 복도 끝 문의 빛을 중심으로 원근 확대와 교실 전환이 약 1.45초간 이어지도록 구현했다.
- 학교 렌더러가 준비되면 실제 시작 카메라로 교실을 그린다. 같은 카메라·방 상태로 플레이를 이어 간다. 전환 중에는 퍼즐 업데이트와 조작 안내를 보류하고, 입장 후 학교 입력을 연결한다. 학교 재방문·별도 미리보기·테스트방은 기존 진입 경로를 사용한다.
- 변경 파일은 `project_code/Out_of_Scale/main.cpp`, `project_code/Out_of_Scale/src/core/PauseMenu.cpp`, `project_code/Out_of_Scale/src/core/PauseMenu.h`, `rooms/school/SchoolPreview.cpp`, `rooms/school/SchoolPreview.h`, `rooms/school/SchoolRoom.cpp`, `rooms/school/SchoolRoom.h`, `illusion-escape-game-plan.md`, 이 기록이다.
- Release x64 빌드와 학교 전환 회귀 검사 36개 통과. 실행 파일에서 Enter·클릭 입장, 입장 중 F2 차단, 입장 후 F2 및 F1 재방문 뒤 즉시 F2 이동, 키보드·마우스·Esc 종료, 테스트방 직접 실행을 확인했다.
- 검증 실행 파일에서 같은 전환 경로의 OpenGL 프레임 68장을 고정 30fps 시계로 캡처했다. GL 오류가 없었고, 복도·중간 겹침·교실·HUD 등장 순서를 확인했다. 앞에 타이틀 정지 구간을 덧붙인 미리보기는 `build/title-001/school-entrance.mp4`다.
- 사용자 직접 플레이에서의 전환 속도 평가는 미확인이다. 학교 그리기 함수는 기존 호출에서 HUD를 기본 표시한다. 로컬 커밋·원격 푸시·main 통합은 미수행이다.

## 2026-11-29 — 출입문 개폐와 문턱 통과

- 사용자가 복도 끝 문이 열리고 그 안으로 들어가는 연출을 요청했다. 원형으로 교실을 드러내던 전환을 문짝·문틀·복도 면의 거리와 가림을 계산하는 방식으로 교체했다.
- 약 3.1초 동안 카메라가 복도를 따라 다가가고, 손잡이와 창이 달린 문짝이 오른쪽 경첩에서 안쪽으로 94도 열린다. 실제 교실은 열린 부분에서 먼저 보인다. 문턱을 지나면서 교실 카메라도 앞으로 0.85m 이동해 기존 플레이 시작 시점에 멈춘다.
- 수정 파일은 `project_code/Out_of_Scale/src/core/PauseMenu.cpp`, `project_code/Out_of_Scale/src/core/PauseMenu.h`, `project_code/Out_of_Scale/main.cpp`, `rooms/school/SchoolPreview.cpp`, `rooms/school/SchoolPreview.h`, `illusion-escape-game-plan.md`, 이 기록이다.
- Release x64 빌드 및 기존 학교 전환 검사 36개 통과. 실제 실행에서 Enter·클릭으로 첫 입장, 전환 중 F2 차단, 종료 후 학교 조작 및 F1 재방문, 타이틀 종료를 확인했다.
- 30fps 고정 시계로 실제 OpenGL 프레임 116장을 읽어 복도 접근, 문틈과 손잡이의 회전, 문턱 통과, 교실 HUD 등장 순서를 확인했다. GL 오류 없음. 미리보기는 `build/title-001/school-doorway.mp4`다.
- 담당 범위는 첫 입장 화면이다. 이번 버전의 속도와 연출에 대한 사람의 직접 플레이 평가는 미확인이다. 로컬 커밋·원격 푸시·main 통합은 미수행이다.

## 2026-11-29 — 입장 효과음, 타이틀 방 바로가기와 공유

- 사용자가 기존 무료 효과음 사용, 화면에 안내를 추가하지 않는 방 바로가기, 기존 saenu에 타이틀만 공유하는 방식을 선택했다.
- 3.10초 입장 트랙에는 Kenney가 배포한 기존 OGG를 편집해 사용했다. 원작자 웹사이트에서 두 ZIP을 내려받고 각각의 License.txt에서 Creative Commons Zero를 확인했다. [Impact Sounds](https://kenney.nl/assets/impact-sounds) · [RPG Audio](https://kenney.nl/assets/rpg-audio)
- Impact Sounds의 `footstep_concrete_000.ogg`부터 `004.ogg`까지를 섞어 복도에 배치하고, 문턱 안쪽 발걸음에는 `footstep_wood_002.ogg`를 사용했다. RPG Audio의 `doorOpen_2.ogg`와 `creak2.ogg`는 문짝이 열리기 시작하는 0.95초와 회전 중인 1.35초에 맞췄다. 편집은 타이밍, 음량, 좌우 위치와 짧은 반사음 조정이다.
- 타이틀의 F1 학교·F2 군대·F3 회사·F4 내 방은 해당 빌드의 기존 방 이동 경로를 쓴다. 바로가기는 입장 영상과 소리를 건너뛴다. 일반 시작에서는 화면의 진행 시간에 맞춰 트랙을 재생하고 포커스를 잃으면 함께 일시정지한다.
- 추가 자산과 코드: `project_code/Out_of_Scale/assets/title-entrance.wav`, `rooms/shared/TitleEntranceAudio.h`. 공유 대상에는 기존 타이틀 PNG, 메뉴·학교 진입 렌더링, 자산 복사 설정, 공식 기획서의 타이틀 문단과 이 기록도 포함한다.
- 현재 작업 폴더와 원격 기준 공유본에서 Release x64 빌드 및 F1~F4 직접 실행을 각각 확인했다. 학교 전환 회귀는 작업 폴더 36개, 공유본 21개 통과. 공유본에서 타이틀 하단에 단축키 문구가 없는 실제 화면을 확인했다.
- 최종 WAV는 스테레오 PCM 32 kHz, 3.10초, -26.0 LUFS, true peak -3.6 dB다. 공유본 프로세스의 Windows 오디오 미터에서 대기 중 피크 0, 입장 중 피크 0.661을 확인했다. 재생 장치의 위치를 읽어 일시정지·재개를 확인했다. 사람이 직접 듣고 판단한 음량 밸런스는 미확인이다.
- 공유 기준은 기존 `origin/saenu`의 `33388d3`이며 이 기록을 포함한 타이틀 단일 커밋으로 푸시한다. 푸시 직전 `origin/main`·`origin/yoon778`의 GIT-20261128-01 및 기존 saenu의 SCHOOL-014를 확인했다. 기존 학교 커밋 두 개와 회사 구현은 별도 로컬 작업으로 보존한다. F3는 원격 saenu 기준에서는 회사 프리뷰, 현재 작업 폴더에서는 개발 중인 회사 방으로 이동한다. main 통합은 미수행이다.

## 2026-11-29 — main 통합

- 김새누 담당 AI가 사용자의 main 병합 요청에 따라 기존 main의 `062295b`에 타이틀 커밋 `9512771`을 병합했다. 커밋 직전 origin/main과 origin/yoon778의 GIT-20261128-01을 확인했다.
- 충돌 파일은 `project_code/Out_of_Scale/main.cpp`와 `rooms/school/SchoolPreview.h`다. main의 오디오 초기화·종료, 전체화면 복구와 학교 음향 업데이트를 유지하고, 첫 입장에만 타이틀 연출 콜백을 연결했다.
- 통합본 Release x64 빌드 성공. 실제 실행 파일에서 일반 시작·교실 진입 후 조작 및 F1~F4 직접 입장을 확인했다. Windows 오디오 미터에서 타이틀 대기 피크 0, 학교 입장 중 피크 0.661을 확인했다.
- 학교 전환 검사 21개 통과. 새 빌드 폴더에서는 기존 검사 스크립트가 요구하는 ParadeGround.obj가 게임 프로젝트 빌드에서 제외되어, 동일 Release 런타임으로 해당 테스트용 객체를 별도 컴파일한 뒤 원래 스크립트를 재실행했다.
- 공유 대상은 기존 origin/main이다. 이 기록을 포함한 병합 커밋이 통합 이력이다. saenu 작업 폴더의 미공유 학교·회사 변경은 이번 병합 범위 밖이다.
