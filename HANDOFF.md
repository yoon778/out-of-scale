# 나가도 되나요? · Claude Code 인수인계

## 1. 프로젝트

두 명이 Windows C++20·OpenGL로 만드는 컴퓨터그래픽스 수업용 1인칭 방탈출 게임. 학교 → 군대 → 회사 → 내 방을 거치며 한 사람의 삶을 따라감. 《슈퍼리미널》에서 가져온 두 원리는 **바라보는 거리로 물체 크기를 바꾸는 것**, **한 시점에서 겹쳐 보이는 형상을 실제 통로로 만드는 것**. 마지막에는 네 시기의 물건을 직접 쌓아 지나온 삶을 돌아봄

## 2. 현재 플레이 가능한 범위

2026-12-03 원격 확인. 인계 문서 작성 직전 `yoon778`과 `origin/yoon778`은 `5787984`에서 일치했고 미커밋·미추적 파일 없음. 공유 `origin/main`은 `a20b819`로 당시 개인 브랜치가 5커밋 앞섬. 회사는 이미 main에 들어갔고, 이후 회사 빌드 수정·군대→회사 연결·흰빛 전환·기억 홀 원본 소품·내레이션 조사 기록은 yoon778에 있음

| 방 | 지금 풀 수 있는 퍼즐과 다음 방으로 가는 조건 |
| --- | --- |
| F1 학교 | 창가 공책을 키워 거울로 읽고 칠판을 **2·4·1·3**으로 맞춤. 프로젝터와 시점으로 계단을 만들고, 열쇠 크기·착시 문·계단실 발판을 풀어 내려감. **1층 현관**이 열리면 걸어서 F2 진입 |
| F2 군대 | 생활관에서 철판을 키워 발판 두 개를 동시에 누르면 장비함이 열림. 다른 아홉 관물대를 본떠 빈 관물대 위에 침구, 가운데에 군장, 아래 칸에 방독면을 놓으면 TV가 켜짐. 키운 TV의 검은 화면을 통과해 초승달을 떼고, 달빛으로 반사띠를 보며 두 번 꺾이는 암흑 동굴을 통과함. 달을 공중에 놓아 기둥 그림자 위로 참호를 건넘. 추락하면 사다리로 복귀. 맞은편 땅에 착지해 열린 **전역문 안쪽**까지 걸어가야 F3 진입 |
| F3 회사 | 사무실 업무를 반복하면 맞은편 사무실이 다가옴. 창문을 건너 EXIT로 반복 계단에 들어감. 시설관리실의 달을 보관함에 굴리고 납작해진 판의 탭을 당겨 차량에 탑승. 도시에서 **룸미러 속 골목으로 후진 → 권양기로 도로 연결 → 광고판과 차 위치 정렬** 후 마지막 양개문으로 주행하면 F4 진입 |
| F4 내 방 | 벽 모니터 속 실습 창의 X를 E로 닫고 바탕화면의 ‘열쇠’ 파일에서 열쇠를 꺼냄. 장롱의 빈 홈과 같은 윤곽을 부엉이 그림의 나뭇결에서 찾아 E로 집어 장롱에 붙임. 열쇠로 장롱을 열면 높이 22m 기억 홀 등장. 네 구역에 놓인 **구역별 5개, 총 20개** 소품을 집고 키우고 돌려 자유롭게 계단을 쌓음. 추락해도 쌓은 물건은 유지. **15m 출구에서 E로 문을 열고 걸어 나가면** 아침빛과 느려진 학교 테마로 엔딩 연출 |

기억 홀의 침상·관물대·TV, 교실 책상, 프린터, 내 방 책장 등은 원래 방의 모습과 비율을 가져온 독립 소품. 다른 방에서 들고 올 필요 없음. 학교의 별 낙서 공책, 군대의 편지, 회사의 사원증이 내 방 책장에 모이는 배치로 이야기를 전달함

## 3. 파일 지도

경로는 이 문서가 있는 Git 루트 기준. 팀 실행 스크립트가 아래 Visual Studio 프로젝트를 직접 빌드하고 MSBuild가 반환한 실행 파일을 시작함

| 무엇을 바꿀 때 | 시작할 파일 |
| --- | --- |
| 팀 게임 시작·방 연결·공통 Esc·개발 이동 | [main.cpp](project_code/Out_of_Scale/main.cpp) · [팀 솔루션](project_code/Out_of_Scale/Out_of_Scale.slnx) · [빌드 설정·리소스 복사](project_code/Out_of_Scale/Out_of_Scale.vcxproj). 학교 전용 `rooms/school/preview/`는 별도 프리뷰 |
| 플레이어·음향·집기 | [공통 코어](project_code/Out_of_Scale/src/core/)의 Player·PauseMenu·Audio, [원근 집기 계산](project_code/Out_of_Scale/rooms/shared/PerspectiveCarry.h), [배경음·효과음 원본](assets/audio/) |
| 학교·회사 | [학교](project_code/Out_of_Scale/rooms/school/)의 SchoolRoom·SchoolCorridor가 퍼즐, SchoolPreview·SchoolRenderer가 학교 입력·화면을 담당. [회사](project_code/Out_of_Scale/rooms/office/)의 OfficeRoom.h에서 시작해 OfficeCorridor.h, OfficeTrafficPuzzle.h, OfficeRoadPuzzles.h 순으로 추적 |
| 군대 | [MilitaryRoom.cpp](project_code/Out_of_Scale/rooms/military/MilitaryRoom.cpp)가 생활관·달·그림자·통과 판정, [CaveScene.inc](project_code/Out_of_Scale/rooms/military/CaveScene.inc)가 동굴. [군대 방 맵.blend](<project_code/Out_of_Scale/rooms/military/design/군대 방 맵.blend>) → 같은 폴더의 export_geometry.py → MilitaryGeometry.inc |
| 내 방 | [HomeRoom.cpp](project_code/Out_of_Scale/rooms/home/HomeRoom.cpp)가 모니터·그림·장롱·기억 홀을 연결. ComputerScreen.cpp와 HomePicture.h가 앞부분, [HomeFinale.cpp](project_code/Out_of_Scale/rooms/home/HomeFinale.cpp)와 [FinalePropCatalog.h](project_code/Out_of_Scale/rooms/home/FinalePropCatalog.h)가 쌓기·충돌·소품 배치, HomeEnding.h가 엔딩. [내 방.blend](<project_code/Out_of_Scale/rooms/home/design/내 방.blend>) → 같은 폴더의 export_geometry.py → HomeGeometry.inc |
| 빌드 결과·기록 | 팀 Release는 `project_code/Out_of_Scale/x64/Release/Out_of_Scale.exe`. 옆의 `assets/`와 `project_code/Out_of_Scale/rooms/home/coursework/sphere.obj`도 실행 리소스. Blender 원본은 런타임에서 직접 열지 않음. `build/`는 검사·캡처 산출물. 방 상태는 실행 중 메모리에 유지되며 재시작용 세이브 경로는 확인되지 않음. [기획](illusion-escape-game-plan.md) · [작업 기록](docs/tasks/) · [과제 자료](서류들/) |

## 4. 이어서 지킬 결정

- 일반 동선에서는 문 안쪽의 흰빛을 통과한 뒤 약 0.9초 동안 다음 방이 서서히 보임. 생활관 내부 TV는 검은 화면, 최종 출구는 아침빛. F1~F4 개발 이동은 즉시 전환돼 자연 전환 검수에는 사용할 수 없음
- 학교·회사의 내부 퍼즐은 새누 담당. 군대·내 방은 설명 글과 정답 표시를 줄이고, 전선·다른 관물대·액자 나뭇결 등 배치로 단서를 전달. 달은 놓은 자리에 떠 있고 점선 없이 그림자가 통행 범위를 결정함
- F4 홀에서 소품은 집기·회전·쌓기를 공유함. 학교나 회사 원본 형상이 바뀌면 `python project_code/Out_of_Scale/rooms/home/design/team_props_export.py` 실행 후 생성된 `project_code/Out_of_Scale/rooms/home/design/team_props.inc`의 차이를 검토. 내 방 인덱스 확인은 `python project_code/Out_of_Scale/rooms/home/design/index_bedroom_props.py --check`
- 군대 연병장은 소스·에셋을 보관한 시제품. F4 미니어처·옆방 회전·RPG 가벽 파괴·문짝 키우기는 이전 설계. 현재 엔딩은 기억 홀 등반. **정상에서 RPG로 문 파괴**, **세 장소의 방송과 정상 회상 내레이션**은 제안 단계로 대사·녹음·구현 미확정
- 기획서에는 과거 주차 계획이 함께 남아 있음. F4는 기획서 7절과 현재 HomeRoom → HomeFinale 흐름이 기준. 회사의 예전 ‘58초 자동 주행 후 종료’도 현재는 도중에 멈춰 도시 퍼즐 세 개를 푸는 흐름으로 교체됨

## 5. 담당과 협업

| 담당 | 소유 범위 |
| --- | --- |
| 새누 · 팀장 · `saenu` | F1 학교·F3 회사, 시점 정렬·실물화와 회사의 크기 변경 연동 |
| 윤서 · `yoon778` | F2 군대·F4 내 방, 집기·놓기·원근 크기 변경, 방 연결·엔딩 전환 |
| 공동 | 전체 동선, 통합 테스트, 보고서·발표·영상. main 통합 담당은 고정하지 않음. 공통 입력·렌더러·빌드 설정·데이터 형식 변경은 영향받는 담당과 먼저 조율 |

- 새 작업은 목표·실행 순서·완료 확인 방법을 짧게 제시. 전제가 틀리거나 더 나은 방법이 있으면 근거와 영향을 알리고, 방향이 크게 갈릴 때만 추천안과 함께 한 가지 질문
- 작업 전과 커밋 직전 `git fetch origin`, `git status -sb`로 브랜치·기존 변경 확인. [담당표](docs/TEAM.md), [협업 규칙](docs/ai-collaboration-rules.md), 상대의 관련 작업 기록과 실제 차이 확인. 기존 수정·원본 에셋·다른 작업 트리를 보존하고 같은 파일의 동시 편집은 조율
- 변경마다 담당 기록을 `docs/tasks/`에 남김. 윤서 작업은 검증 결과·미검증 사항을 적어 코드와 함께 `yoon778`에 커밋·푸시. **main 병합은 윤서가 해당 작업에 대해 요청할 때만** 새누의 최신 변경을 확인한 뒤 진행
- 버그는 가능하면 수정 전후 같은 경로로 재현. Claude는 CLI 빌드·자동 검사, 연결된 에디터 MCP의 읽기 전용 상태·로그 확인을 담당. 직접 플레이·화면·소리 평가는 사용자 담당. Computer Use는 해당 작업에서 명시적으로 요청한 경우만 사용

## 6. 실행과 검증

Windows PowerShell에서 저장소 루트 기준. Visual Studio C++ 도구 집합 v145, Windows SDK 10.0.26100.0, x64 GLFW·GLEW·GLM 환경 사용. 아래 빈 OpenGLRoot는 이 PC에 설정된 정적 라이브러리를 선택함. 별도 라이브러리 묶음을 사용하는 PC는 해당 경로를 `-OpenGLRoot`로 지정

```powershell
# 자동 검증 · 게임 화면 조작 없음
& .\tools\play-release.ps1 -BuildOnly
& .\project_code\Out_of_Scale\tests\run-school-transition.ps1 -OpenGLRoot ''

# 사용자가 직접 플레이할 때 · 팀 기준(STRUCTURE-001)은 Visual Studio 실행
# project_code\Out_of_Scale\Out_of_Scale.slnx → Debug / x64 → F5
# 루트 play-release.cmd는 이제 이 안내만 출력함
```

- **이번 인계에서 확인함 (12월 3일)** · x64 Release 빌드 성공. 학교·군대·회사 연결과 개발 이동 자동 검사 **54개 통과, 실패 0개**. F4 내 방 소품 인덱스와 학교·회사 원본 소품 추출 결과가 저장된 데이터와 일치
- **이전 검증 기록** · [B-054](docs/tasks/B-054.md)에서 세 출구의 개방과 흰빛, 회사 도시 검사 확인. [B-055](docs/tasks/B-055.md)에서 F4 회귀 45개·충돌 검사 128개 통과. 소품을 12번 놓고 일반 점프로 3.5 → 7.4 → 11.2 → 15m까지 올라 문을 통과함. 27개 시점은 숨김 OpenGL로 검사. 이 수치는 당시 개별 검수 결과
- **사용자 직접 확인 경로** · 타이틀 ‘게임 시작’ → 학교 현관을 걸어 나감 → 생활관 TV·동굴·다리·전역문 → 회사의 세 도시 퍼즐과 차량 출구 → 내 방 장롱·쌓기·15m 출구. 흰빛 뒤 조작 복귀, 발판 끼임, 효과음 크기와 엔딩 체감을 확인. 현 버전 전체 연속 완주의 사용자 확인은 미기록
- 조작은 WASD·마우스 시점·Space 점프·E 상호작용·Esc 일시정지. 휠과 R은 방·물체에 따라 사용. 빠른 재현은 F1~F4, 기억 홀 15m 출구 앞은 F5, 회사 계단은 F9. 야외 훈련장에서 F2를 누르면 생활관으로 복귀

## 7. 다음 작업 순서

1. ~~새누와 학교 조작 기준 합의~~ · 완료. 새누의 독립 8단계 칠판과 E 실물화를 채택해 통합함([B-058](docs/tasks/B-058.md)). 이후 진행은 [B-059](docs/tasks/B-059.md)~[B-061](docs/tasks/B-061.md)
2. **네 방 연속 플레이 검수** · Visual Studio Debug x64로 개발 키 없이 엔딩까지 진행. F2 추락·사다리 복귀, F3 첫 진입의 순간 끊김, F4 놓기·등반·마지막 문턱을 우선 확인. [B-053](docs/tasks/B-053.md)의 성능 값은 한 PC의 고정 시점 측정치. 실제 플레이에서 문제가 보이면 방·행동·기대/실제 결과를 기록해 담당에게 전달
3. **과제 제출본 준비** · 기획서 기준 내부 목표 **12월 5일**, 제출 **12월 6일 23:59**로 강의 공지 재확인 필요. 두 담당 검수 후 프로젝트·리소스·Release 실행 파일과 필요한 라이브러리를 묶어 다른 경로에서도 실행 확인. 보고서·발표·영상에는 실제 학생 결정·수정·플레이 검수와 AI 활용 내역을 구분해 정리
