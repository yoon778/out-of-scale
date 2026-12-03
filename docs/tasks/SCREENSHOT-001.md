# SCREENSHOT-001 — F12로 현재 게임 화면 저장

현재 상태는 사용자 요청에 따른 기능 폐기다. 아래 구현 기록은 폐기 전 이력이다.

## 작업 시작

- 2026-11-29 / 김새누 작업 지원 / `saenu` / 시작 커밋 `f4d9599`.
- 사용자 요청은 게임 안에서 F12로 현재 장면을 저장하는 것이다. 공식 기획서의 공통 조작, 공유 타이틀 기록 `origin/main:docs/tasks/TITLE-001.md`와 상대 담당의 `origin/yoon778:docs/tasks/B-048.md`를 확인했다.
- 완료 기준은 포커스를 유지한 채 게임 해상도의 PNG를 저장하고, 타이틀·입장·방·일시정지 화면에 보이는 내용을 보존하는 것이다.

## 진행·인계

- 2026-11-29 / 로컬 구현·검증 완료. F12를 처음 누른 이벤트에 반응하고 UI를 모두 그린 다음 버퍼를 교환하기 직전에 캡처한다. OpenGL의 아래쪽부터 저장되는 픽셀 행을 뒤집어 PNG를 기록한다.
- 저장 위치는 Windows 사진 폴더 아래 `Out of Scale`이다. 날짜·시간과 프로세스 ID·일련번호로 파일을 구분한다. 저장 오류는 콘솔에 남긴다.
- 공통 캡처 코드: `rooms/shared/Screenshot.h`, `rooms/shared/Screenshot.cpp`.
- 게임 입력·렌더링 연결: `project_code/Out_of_Scale/main.cpp`, `project_code/Out_of_Scale/src/core/PauseMenu.cpp`, `rooms/school/SchoolPreview.cpp`.
- 빌드·검사 연결: `project_code/Out_of_Scale/Out_of_Scale.vcxproj`, `rooms/school/preview/SchoolPreview.vcxproj`, `project_code/Out_of_Scale/tests/run-school-transition.ps1`. 작업 기록은 `docs/tasks/SCREENSHOT-001.md`다.
- 통합 게임 x64 Debug·Release와 학교 프리뷰 x64 Release 빌드 성공. 기존 학교 전환 검사 36개 통과.
- 실제 Debug 게임 창에 F12 입력을 보내 타이틀·입장 연출·학교·학교 일시정지·회사 화면을 각각 저장했다. PNG 5장이 모두 창 크기와 같은 1920×1080이었고, 이미지에서 방향과 장면, 일시정지 메뉴를 확인했다. 타이틀에서 F12 반복 입력을 포함해 길게 누른 동안 한 장만 생성됐다.
- 군대·내 방은 회사와 같은 입력 및 화면 출력 경로를 사용한다. 두 방의 개별 캡처와 사용자의 직접 플레이 확인은 미수행이다.
- 팀 인계 시 공용 게임·학교 프리뷰의 빌드에 Screenshot.cpp를 함께 포함한다. 기존 작업 폴더의 다른 변경은 별도 작업이다. 로컬 커밋·원격 푸시·main 통합 미수행.

## 2026-11-29 — 사용자 요청으로 F12 캡처 폐기

- 사용자가 F12를 누른 뒤 컴퓨터가 멈췄다고 보고하여 기능을 폐기했다. 멈춤 원인은 미확인이다.
- 공통 캡처 소스 두 파일을 삭제하고 게임, 학교, 타이틀의 키 처리와 화면 출력을 원래 경로로 돌렸다. 게임·학교 프리뷰 프로젝트 및 학교·회사 검사 스크립트에서 캡처 모듈 연결을 제거했다. 회사 검사 스크립트 경로는 `rooms/office/tests/run-blockout.ps1`이다.
- 게임·프리뷰 소스 및 빌드·검사 설정에서 F12 캡처 참조가 사라진 것을 확인했다. 학교 전환 검사 36개 통과. 기존 저장 이미지는 보존했다. 로컬 커밋·푸시·병합 미수행.
- 통합 게임 x64 Release와 학교 프리뷰 x64 Release를 재빌드했다. 기본 Debug 경로의 실행 파일이 사용 중이어서 별도 출력 폴더에서 Debug 빌드를 검증했다. 기본 경로의 Debug·Release와 학교 프리뷰 Release 바이너리에도 폐기한 PNG 작성기의 고유 오류 문자열이 모두 없음을 확인했다.

## 2026-11-30 — 기존 작업 보존 커밋
- 사용자 지시로 현재 파일 전체를 보존한다. 겹친 다른 기능도 유지한다.
- 공유 확인: origin/main TEAM 및 origin/yoon778 B-052.
- 이번 검증: Git 변경 범위 확인. 당시 검증은 위 기록을 참고하며 새 실행 검증은 STRUCTURE-001에서 진행한다.
- 로컬 커밋: 이 기록과 함께 저장. 원격 푸시와 main 통합 미수행.
