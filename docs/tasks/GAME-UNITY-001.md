# GAME-UNITY-001 네 방의 조작과 화면, 이동 흐름 통합

## 작업 시작

- 2026-12-03 / 김새누·Codex / saenu / 시작 cc7fa5d
- 기획서 illusion-escape-game-plan.md 공통 규칙과 방별 전환, docs/office-room-design.md, OFFICE-CCTV-CITY-002, B-058 확인.
- 목표와 완료 기준은 달리기 없이 네 방에서 같은 보행과 상호작용 피드백을 사용하고, 문을 지나 다음 공간에 이어서 걸으며 마지막 탈출 후 다시 시작할 수 있게 하는 것.
- 공통 플레이어·렌더링·메뉴와 학교, 군대, 회사, 내 방의 입력 및 전환에 걸친 변경.

## 진행·인계

- 2026-12-03 구현 및 자동 검증 완료. 사람의 직접 플레이 미확인.
- 보행 4m/s와 가속·제동, 시야각 68도, 마우스 감도, 일반 점프·중력을 공유한다. 도로 하차에도 보행 응답을 적용하고 전용 운전·장치 조작은 유지했다. Shift 가속과 안내 제거.
- 조준점, E 동작, 놓기 불가 표시와 휠 방향을 정리했다. 깊이 경계선·접촉 음영과 색 보정을 공유하고 각 방의 조명과 기존 가구 모델은 유지했다. 하차 발걸음과 퍼즐 완성 효과음을 연결하고 기존 음악 전환을 유지했다.
- 학교 문 너머 생활관과 전역문 너머 업무동을 미리 보여 주고 통과 시 방향·보행 속도를 넘긴다. 회사 첫 진입 시 6m 유리 통로에서 걸어 들어온다. 책상 모형 반전은 유지했다. 마지막 문 이후 제작진 화면과 타이틀 복귀, 새 게임 초기화를 연결했다.
- 공유 기록 확인 대상은 origin/main의 docs/tasks/OFFICE-CCTV-CITY-002.md와 origin/yoon778의 docs/tasks/B-058.md, B-059.md, B-060.md. 최신 4b35b43의 별도 타이틀·메뉴·크레딧 작업과 main.cpp, PauseMenu, 전환 검사가 겹친다. 상대 브랜치는 수정하지 않았다. 통합 시 엔딩 중복과 타이틀 음악, 일시정지 화면을 함께 확인할 것.
- 로컬 커밋은 이 기록과 같은 커밋. 원격 푸시 및 main 통합 미수행.

## 날짜별 진행 및 검증

- 2026-12-03 Visual Studio UI Debug x64 게임 빌드 성공. 같은 구성의 임시 검사 프로젝트에서 학교 1,063개, 계단 660개, 도로 11,203개, 전환·엔딩·재시작 90개, 회사 통합 1,692개 각각 실패 0개. 검사 범위 일부 중복.
- 학교 점프 우회 발견 후 점검 발판 위에 낮은 덕트를 배치했다. 회사 자동 조작이 경비실 책상을 보며 멈춰 검사 시선을 CCTV 높이로 수정했다. 기존 장시간 검사는 중단하고 회사 통합 재검사에서 게임 루프의 렌더링을 일부 프레임으로 줄여 실제 입력 콜백과 세 도로 퍼즐, 내 방 진입, F9 초기화를 확인했다.
- 생활관 진입, 업무동 통로, 마지막 문, 엔딩 캡처 확인. 마지막 구간은 지정 위치에서 시작했다. 처음부터 끝까지 수동 플레이, 직접 청음과 장시간 프레임 성능은 미확인.
- AI 활용 요청은 네 방의 조작감·화면 통일. 사용자가 달리기 제외를 명시해 공통 이동과 양쪽 Shift 회귀 검사에 반영했다. 사용자 체감 평가는 미확인.

## 실제 수정 파일

- docs/office-room-design.md
- illusion-escape-game-plan.md
- project_code/Out_of_Scale/main.cpp
- project_code/Out_of_Scale/rooms/home/HomeFinale.cpp
- project_code/Out_of_Scale/rooms/home/HomeFinale.h
- project_code/Out_of_Scale/rooms/home/HomeRoom.cpp
- project_code/Out_of_Scale/rooms/home/HomeRoom.h
- project_code/Out_of_Scale/rooms/military/MilitaryRoom.cpp
- project_code/Out_of_Scale/rooms/military/MilitaryRoom.h
- project_code/Out_of_Scale/rooms/office/OfficeCorridorDraw.inc
- project_code/Out_of_Scale/rooms/office/OfficeCorridorInteraction.inc
- project_code/Out_of_Scale/rooms/office/OfficeNight.inc
- project_code/Out_of_Scale/rooms/office/OfficeNightHelpers.inc
- project_code/Out_of_Scale/rooms/office/OfficeRoadDraw.h
- project_code/Out_of_Scale/rooms/office/OfficeRoadPuzzles.h
- project_code/Out_of_Scale/rooms/office/OfficeRoom.h
- project_code/Out_of_Scale/rooms/office/OfficeTrafficDraw.h
- project_code/Out_of_Scale/rooms/office/OfficeTrafficPuzzle.h
- project_code/Out_of_Scale/rooms/office/README.md
- project_code/Out_of_Scale/rooms/office/tests/OfficeBlockoutTests.cpp
- project_code/Out_of_Scale/rooms/school/SchoolCorridor.cpp
- project_code/Out_of_Scale/rooms/school/SchoolCorridor.h
- project_code/Out_of_Scale/rooms/school/SchoolPreview.cpp
- project_code/Out_of_Scale/rooms/school/SchoolPreview.h
- project_code/Out_of_Scale/rooms/school/SchoolRoom.cpp
- project_code/Out_of_Scale/rooms/school/SchoolRoom.h
- project_code/Out_of_Scale/rooms/school/tests/SchoolRoomTests.cpp
- project_code/Out_of_Scale/src/core/PauseMenu.cpp
- project_code/Out_of_Scale/src/core/PauseMenu.h
- project_code/Out_of_Scale/src/core/Player.cpp
- project_code/Out_of_Scale/src/core/Player.h
- project_code/Out_of_Scale/tests/SchoolTransitionTests.cpp
- project_code/Out_of_Scale/rooms/shared/FirstPerson.h
- project_code/Out_of_Scale/rooms/shared/InteractionHud.h
- project_code/Out_of_Scale/rooms/shared/RoomPassage.h
- docs/tasks/GAME-UNITY-001.md
