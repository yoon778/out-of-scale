# OFFICE-BILLBOARD-001 · 운전석에서 맞추는 노을해안 광고

## 작업 시작

- 2026-12-02 · 김새누 회사 구간 / Codex · `saenu` · 시작 커밋 `ec7a6f6`
- 사용자 요청은 세 번째 도로 퍼즐의 광고 인상을 강화하고 판을 바라보며 조작할 수 있게 하는 것이다. 기존 도시 퍼즐 기획의 판 회전과 차량 전후 이동을 기준으로 삼았다.

## 변경 내용

- 노을해안 관광청의 여행 광고로 구성했다. 상단의 “오늘은, 바다로.”와 관광청 이름 아래 석양, 돛배, 바닷길과 가로수를 인쇄했다. 틀을 통과할 때는 같은 인쇄 풍경이 원경에 맺히고 가로수가 실제 깊이를 갖는다.
- 운전석에서 A/D로 판을 돌리고 W/S로 자동차를 움직인다. 실제 진입 차선과 인쇄된 차선의 폭과 점선 간격을 맞췄다. 각도와 위치를 맞추면 전방을 향해 W로 진입한다.
- 걸어서 조작하는 경로도 유지했다. 오른쪽 손잡이 가까이에서는 광고판을 보며 E로 잡을 수 있다. 조작 중에는 시선이 부드럽게 광고판으로 향하고, A/D와 마우스 좌우가 판을 회전시킨다.
- 변경 파일은 `project_code/Out_of_Scale/rooms/office/`의 `OfficeRoadPuzzles.h`, `OfficeRoadDraw.h`, `OfficeCityStreet.h`, `tests/OfficeTrafficTests.cpp`, `README.md`와 `docs/office-city-illusion-puzzles.md`, `illusion-escape-game-plan.md`, 이 기록이다.

## 검증과 인계

- 로컬 기본 솔루션을 Visual Studio Debug x64 F5로 빌드·실행했다. 디버거에서 P3 시작 상태를 지정하고 실제 게임의 입력 갱신 함수를 호출했다. 운전석에서 시선과 탑승 상태를 유지한 채 판을 정렬하고 전진해 광고 속 도로에 진입했다.
- 보도에서는 손잡이를 잡은 뒤 광고판 방향으로 시선이 돌아가는 동안 판 각도가 바뀌는 것을 확인했다. 운전석, 손잡이, 광고 진입 뒤의 실제 게임 화면을 캡처해 확인했다.
- 기존 도시 검사에 운전석 해결과 광고판을 본 채 손잡이를 잡는 사례를 추가했다. 별도 C++ 검사 전체 실행과 시작부터의 수동 완주, 사용자 조작감 평가는 미확인이다.
- 상태는 인계 가능이다. 커밋 전 공유 기록 `origin/main:docs/tasks/OFFICE-CITY-PUZZLES-001.md`와 `origin/yoon778:docs/tasks/B-056.md`를 확인했다. 이번 기능과 기록만 로컬 커밋에 포함한다. 원격 푸시와 main 통합은 미수행이다.

## 2026-12-02 · 도로 밖의 광고를 진입로로 펼치는 개편

- 담당 김새누 회사 구간 / Codex. 사용자 피드백은 광고판이 갑자기 나타나고 도로 위에 서 있는 인상이 강하다는 것이었다. 기존 도로의 끝, 풀밭 위 광고, 그림에서 나오는 길을 운전석에서 차례로 볼 수 있게 했다.
- 아스팔트와 차선을 해안선 버스 종점에서 마감했다. 왼쪽에 회차 공간과 승강장을 두고 오른쪽 풀밭에는 종점보다 12m 뒤, 차량 중심선보다 오른쪽 8.4m에 광고판을 세웠다. 철제 프레임, 상단 조명, 관광청 로고타입과 “오늘은, 바다로.” 문구를 구성했다.
- A/D로 판을 돌리면 그림 속 차선이 광고 아래에서 종점을 향해 풀린다. W/S로 위치를 맞추면 길이 닿는다. 차체와 시선은 풀밭의 곡선을 따라 광고 안의 도로로 이어진다. 통과 전에는 광고 틀 안에만 입체 풍경을 그리고, 통과하면 인쇄된 해안 풍경이 운전석을 채운다.
- 변경 파일은 `project_code/Out_of_Scale/` 아래 `rooms/office/OfficeRoadPuzzles.h`, `OfficeCityStreet.h`, `OfficeRoadDraw.h`(같은 방), `rooms/office/assets/sunset-coast.png`, `rooms/office/README.md`, `rooms/office/tests/OfficeTrafficTests.cpp`, 같은 tests 폴더의 `run-city.ps1`와 `run-blockout.ps1`, `rooms/school/SchoolRenderer.h`, `rooms/school/SchoolRenderer.cpp`, `Out_of_Scale.vcxproj`다. 기획은 `docs/office-city-illusion-puzzles.md`와 `illusion-escape-game-plan.md`에 반영했다.
- 로컬 기본 솔루션을 Visual Studio Debug x64 F5로 빌드·실행했다. 디버거에서 P3를 시작하고 게임 입력 갱신으로 운전석 회전, 부분 전개 중 잠금, 위치 정렬 뒤 개방, 광고판 평면 통과를 확인했다. 보도 손잡이 경로에서도 광고판 쪽을 보며 회전할 수 있었다. 실제 화면을 캡처해 그림과 도로의 연결, 개방 전후의 가림, 진입 후 배경을 확인했다.
- 도시 C++ 검사에는 초기 분리, 부분 전개, 끝점 연결, 실제 통과 사례를 추가했다. 별도 검사 실행과 처음부터의 수동 완주, 사용자 조작감 평가는 미확인이다. 다른 방은 기존 정물 그림 로딩 경로를 유지하며 같은 렌더러의 이미지 출력 함수를 함께 사용한다.
- 공유 기록을 확인하고 관련 코드·그림·기획·작업 기록만 `saenu` 로컬 기능 커밋에 포함했다. 원격 푸시 및 main 통합은 미수행이다.

<details>
<summary>여행 광고 원화 제작</summary>

ImageGen으로 도로와 글자 없는 인쇄용 풍경을 생성해 `rooms/office/assets/sunset-coast.png`로 저장했다. 글자와 도로, 가로수는 게임에서 그려서 판을 조작할 때 투영과 깊이를 바꿀 수 있게 했다. 생성 프롬프트 원문은 아래와 같다.

> A finished, high quality Korean coastal tourism travel illustration to print edge-to-edge on a WIDE landscape roadside billboard, aspect ratio 2:1. Image only, no lettering, no border. Panoramic hand-separated 1960s lithograph gouache, tactile fine paper grain, lush sophisticated rich petrol teal, malachite water, ultramarine indigo shadows, peach and saffron late afternoon sunlight. An expansive inviting golden sky and peach sun low on upper right; distant folded headlands receding across the left, tiny white cliffside fishing village and lighthouse along left margin, a red-sailed yacht on the far right, long glints in water, dark maritime pines as printed framing at far edges. Natural horizon 65 percent down image, lower center left open with water and shore color for a game engine to overlay a projected road; absolutely no road or lane painted on the illustration, no cars, no letters, no numbers, no trademarks. Intentional elegant layered shapes at distance and beautiful carefully painted detail up close. The uppermost fifth can be cropped by the headline band. Straight-on flat art scan, not a photo of a sign.

</details>
