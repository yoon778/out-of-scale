# OFFICE-CITY-PUZZLES-001 — 차량 도시 착시 세 구간과 회사 모듈 통합

## 작업 시작

- 날짜 / 담당자: 2026-11-30 / 김새누 담당 회사 작업을 지원하는 Codex.
- 상태: 구현·Release 통합 검증·saenu 푸시·main 반영 완료.
- 작업 브랜치 / 시작 기준: saenu / f4d9599. 원격 main 시작 기준 f548bcf.
- 요청: 정체 도로의 룸미러 우회 구현·확인·커밋·푸시·main 병합. 사용자가 빈틈 다리와 광고판 도로까지 추가 요청했고, 별도 작업 폴더 없이 회사 모듈 전체 통합을 지정했다.
- 범위: rooms/office 전체 기존 미공유 모듈, 세 도시 퍼즐, 회사 입력 및 공용 Player의 회사 달리기 연동, 회사 기획·검사·기록.
- 확인 문서: AGENTS.md, docs/ai-collaboration-rules.md, docs/TEAM.md, 공식 기획서 회사 부분, OFFICE-029, OFFICE-CITY-PUZZLES-PLAN-001, GIT-20261129-01.
- 완료 기준: 각 퍼즐을 시간만으로 건너뛸 수 없음, E/마우스/WASD로 풀기 가능, 잘못된 조절·일시정지·초기화·연속 전환 검사, 실제 렌더 캡처, 회사 전체 기존 회귀 검사, 최신 main 기능 보존 후 공유.
- 협업: 본대화 상태 idle 확인. 같은 파일의 동시 수정 없음. 별도 worktree는 사용자 정정 직후 제거하고 모든 구현을 원래 작업 폴더에서 수행했다.

## 진행·인계

- P1: 45~47초 감속 후 정체. 실제 닫힌 정비 셔터와 거울 속 열린 골목을 비교하고 E로 룸미러를 잡아 마우스로 조절한다. S로 후진하면 연결을 고정하고 골목으로 우회한다. 키를 놓으면 멈추며 시선을 돌려도 길이 유지된다.
- P2: 실제 수로로 끊긴 도로. 차 문 E로 하차하고 두 권양기를 조절한다. 패널 사이 빈 공간의 폭·높이가 맞으면 다리가 생긴다. 운전석에 돌아와 W로 건너며 다리는 고정된다.
- P3: 실제 얇은 판 위에 원근 투영한 도로 그림. 회전 손잡이와 차량 W/S 위치를 맞춘 뒤 진입하면 그림을 실제 도로·가로수로 교체해 시차가 생긴다. 틀을 지나 나뭇결과 큰 머그컵이 있는 모형 바깥을 달린 뒤 기존 Home 진입 계약을 사용한다.
- 실제 수정: rooms/office/OfficeTrafficPuzzle.h, OfficeTrafficDraw.h, OfficeRoadPuzzles.h, OfficeRoadDraw.h, OfficeCarEscape.h, OfficeCityStreet.h, OfficeCorridor.h, OfficeCorridorMoon.inc, OfficeCorridorDraw.inc, OfficeRoom.h, tests/OfficeTrafficTests.cpp, tests/OfficeBlockoutTests.cpp, tests/run-blockout.ps1, tests/run-city.ps1, README.md. project_code/Out_of_Scale/main.cpp, Player.cpp/h의 기존 회사 달리기, rooms/school/SchoolPreview.cpp의 F9 분기 한 줄. 회사 기획 및 이 기록.
- 별도 회사 기준 포함: 기존 rooms/office의 방·반복 계단·달·그림 보관함·펜로즈 외관·소품·음원·검사와 OFFICE-001~029 및 장식/소품/기획 기록. 회사 밖의 미커밋 학교 변경은 이 작업에 섞지 않고 보존한다.
- 검증: 세 퍼즐 상태·실제 OpenGL 숨김 렌더 검사 9506 checks / 0 failures. 30/60/144fps, 잘못된 각도/폭/높이/위치 차단, 도보로 장치 도달, 탑승 복귀, 성공 유지, 재시작 확인. 최신 main 기준 회사 전체 검사 913 checks / 0 failures, 학교·군대 전환과 F9 검사 36 checks / 0 failures. 열린 차 문 손잡이 위치·보행 충돌까지 반영한 최종 코드로 확인했다.
- 화면: build/office-mirror/10~17 캡처로 끊긴 도로·조절 장치·생성된 다리·옆에서 본 광고판·통과한 실제 도로·큰 컵 확인. 화면은 박스 기반 프로젝트 스타일이다.
- 미검증: 사용자가 직접 느끼는 조절 난이도·멀미·소요 시간. 이후 책상 위 자유 보행과 작은 내 방 문으로 들어가는 단계는 별도 후속 기획이며 아직 구현하지 않았다.
- 공통 영향: 회사 전용 차량 입력을 기존 메인 콜백에 추가. 최신 Home·군대·오디오·타이틀 구현을 보존한다. F9와 폐기된 F12 상태 유지.
- 최신 공유 기록: origin/main 및 origin/yoon778의 GIT-20261129-01 확인. 커밋 직전 fetch로 f548bcf 유지와 TEAM·AGENTS·GIT-20261129-01을 재확인했다.
- 로컬 구현 커밋: b3fa317. saenu 이력 보존 병합: 6022067. origin/saenu 푸시 및 origin/main의 f548bcf → b3fa317 fast-forward 반영 완료. 강제 푸시 없음.

## 중요한 AI 활용 사례

- 요청 요약: 세 도시 착시 퍼즐을 실제 회사 탈출 뒤에 연결하고 전체 회사 모듈을 공유한다.
- 사람의 수정: 첫 퍼즐만 요청했다가 세 퍼즐로 확대. 별도 작업 폴더 생성을 취소하고 원래 폴더에서 전체 회사 통합을 지정했다.
- 확인 결과: 코드·Release 빌드·자동 조작·화면 캡처로 확인했다. 사람의 최종 플레이 평가는 미확인.

## 화면 증거

[닫힌 실제 셔터·룸미러·연결된 골목](../images/office-mirror-bypass.png) · [빈틈 다리·평면 광고판·실제 도로](../images/office-city-puzzles.png).

## 통합 방식

원래 폴더의 기존 변경을 build/office-city-integration/backup에 보존하고 최신 main에 회사 변경만 얹은 임시 Git 인덱스로 배포 대상을 검증한다. 별도 작업 폴더·worktree·stash는 사용하지 않는다. main에는 기존 saenu의 학교 전용 두 커밋이나 미커밋 학교 변경을 포함하지 않는다. saenu에는 원래 커밋 이력을 유지하며 검증된 회사 커밋을 병합한다. 이후 로컬 미커밋 변경을 3-way 비교로 복원하며 충돌은 양쪽 기능을 보존한다.

## 최종 검증 — 2026-11-30

- rooms/office/tests/run-city.ps1: 9506 checks, 0 failures. 차체 9개 표본의 건물·서비스 문기둥·골목 벽 여유와 30/60/144fps를 포함한다.
- rooms/office/tests/run-blockout.ps1 -Configuration Release: 913 checks, 0 failures. 실제 메인 입력 콜백으로 기존 회사 전체·도시 세 퍼즐·Home 진입·F9 초기화를 통과했다. 학교에서 F9로 바로 계단에 진입하는 검사도 포함한다.
- project_code/Out_of_Scale/tests/run-school-transition.ps1: 36 checks, 0 failures. 기존 학교·생활관 전환과 회사 F9 검사. 이 파일의 기존 미공유 F9 검사도 회사 통합 대상에 포함했다.
- 통합 실행 파일 Release 빌드 성공. Debug 빌드 및 사람의 직접 플레이·청감 검수는 이번 작업에서 수행하지 않았다. 테스트에서 기존 main의 미사용 mods 템플릿 경고가 있으며 오류는 없다.
- 첫 학교 F9 검사 실행기는 학교의 별도 이벤트 루프를 모의 입력에 연결하지 않아 대기했다. 학교 프리뷰를 검사 번역 단위에 포함해 실제 콜백을 구동하도록 수정한 뒤 913개를 통과했다. 게임 자체의 대기 오류는 아니었다.
- 문서 UTF-8·수정 문서 링크, 회사 변경 범위, diff 공백 검사 확인. 로그는 build/office-city-integration, build/office-city, build/office-blockout/Release, build/school-transition-tests에 있다.

## 원격 공유 — 2026-11-30

- 회사 전체 154개 파일을 b3fa317에 기록했다. main 기준 변경은 회사 모듈·기획·증거와 main 입력, Player 달리기, 학교 프리뷰의 F9 분기, 관련 전환 검사뿐이다. 최신 군대·Home·오디오·타이틀 구현은 보존했다.
- 기존 saenu의 e2912f6·f4d9599 학교 커밋은 6022067의 부모 이력으로 유지한다. 이 두 학교 커밋을 main에 추가하지 않았다.
- 구현 공유 시점에 origin/saenu=6022067, origin/main=b3fa317 확인. 이후 이 기록의 공유 결과 갱신은 문서 커밋으로 반영한다.
- 원래 폴더의 미커밋 학교 변경과 학교 기록·PerspectiveView.h는 보존했다. 회사 밖의 남은 변경은 별도 작업 대상이다.

- 로컬 변경 복원 뒤 Release 재빌드 및 학교·군대 전환/F9 36개 재검증도 통과했다. 복원 검증 로그: build/office-city-integration/restored-transition.log. 본 작업의 코드·검증·공유는 완료했다.
