# OFFICE-BALCONY-LAMP-001 · 승차장 외부 풍경과 작업등 내려놓기

## 작업 시작

- 2026-12-02 · 김새누 회사 구간 / Codex · `saenu` · 시작 커밋 `8dd7f5c`
- 사용자 요청은 계단실 출구에서 승차장까지 바깥 펜로즈 삼각형을 빼고, 들고 다니는 작업등을 내려놓을 수 있게 하는 것이다.
- 공식 기획서 회사 구간과 `OFFICE-PENROSE-BALCONY-001`, `OFFICE-CCTV-CITY-002`의 동선을 확인했다. 완료 기준은 발코니 화면과 작업등 내려놓기·회수 동작 확인이다.

## 변경과 인계

- 발코니에서는 맞은편 건물 외벽과 바닥, 기둥, 창을 그린다. 펜로즈 모형 비교는 경비실 CCTV에서 보여 준다. 발코니의 관찰 지점 표식을 걷고 안내를 승차장 방향으로 바꿨다.
- 가까운 바닥을 보고 E를 누르면 그 자리에 작업등을 세운다. 계단에서는 디딤판 중앙에 놓고 벽과 가구가 가로막은 곳에는 놓지 않는다. 놓인 작업등을 조준하고 E를 누르면 회수한다. 바닥에 있는 동안 천장 거치대는 비어 있다.
- 변경 파일은 `project_code/Out_of_Scale/rooms/office/` 아래의 `OfficeCorridor.h`, `OfficeCorridorInteraction.inc`, `OfficeCorridorDraw.inc`, `OfficeOverlook.h`, `OfficePenroseShowcase.h`, `tests/OfficeBlockoutTests.cpp`, `README.md`와 `docs/office-room-design.md`, `illusion-escape-game-plan.md`, 이 기록이다.

## 2026-12-02 검증

- 로컬 기본 솔루션의 Visual Studio Debug x64 F5 빌드와 게임 실행을 확인했다. 디버거에서 위치와 시선을 지정하고 실행 중인 게임의 상호작용 함수를 호출했다. 천장에서 떼기, 계단에 놓기, 빈 거치대에서 복제 방지, 계단에서 회수, 발코니에 놓기와 회수를 확인했다.
- 실제 게임 창에서 기존 관찰 지점 정면에 난간과 건물 외벽이 보이는 화면을 확인했다. 같은 지점의 바닥에 놓인 작업등과 `E · 스탠드 다시 들기` 안내도 확인했다.
- 기존 C++ 검사에 계단·발코니 배치와 회수 사례를 추가하고, 폐기된 외부 삼각형 정렬 검사를 제거했다. 별도 통합 검사와 전 구간 수동 완주는 미실행이다. 사용자 플레이 검토는 미확인이다.
- 상태는 인계 가능이다. 커밋 전 `origin/main:docs/tasks/OFFICE-CITY-PUZZLES-001.md`, `origin/yoon778:docs/tasks/B-056.md`를 확인했다. 이번 변경과 기록만 로컬 커밋에 포함한다. 원격 푸시와 main 통합은 미수행이다.
