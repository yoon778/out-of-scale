# 회사·학교 메쉬 정리

## 작업 시작

- 날짜 / 작업 ID: 2026-11-30 / GEOMETRY-001
- 담당자: 김새누 / Codex
- 상태: 인계 가능
- 작업 브랜치 / 시작 기준: saenu / 5690901
- 확인한 기획서·관련 작업: docs/TEAM.md, docs/ai-collaboration-rules.md, illusion-escape-game-plan.md, docs/office-room-design.md, OFFICE-POLISH-001, SCHOOL-015/016.
- 목표: 회사와 학교의 발견된 면 겹침·열린 입체·법선 문제를 수정하고, 해당 생성 메쉬를 쿼드 기반으로 구성한다.
- 완료 기준: 메쉬 수치 검사, 두 방 빌드와 기존 퍼즐 검증, 숨긴 창에서 화면 캡처 확인. GPU 최종 삼각형 변환은 유지한다.
- 의존 관계: 다른 대화에서 진행 중인 회사 일회성 상호작용 및 달 유도 변경을 보존한다. 해당 로직은 이번 작업 범위가 아니다.

## 진행·인계

- 마지막 갱신 / 현재 상태: 2026-11-30 / 구현 및 아래 범위 검증 완료
- 변경 내용과 이유:
  - 공통 쿼드 생성기와 검사기 추가. 공유 정점, 바깥쪽 면 방향, 선형 분할을 사용해 모서리 형태를 보존한다.
  - 회사: 뒤집힌 보·난간 면 방향 수정, 계단 상자 중첩을 닫힌 연속 계단으로 교체, 계단참/접근부의 같은 높이 면을 하나로 통합.
  - 회사 그림 퍼즐: 그림의 레이어별 깊이 오프셋 대신 동일 평면에서 순서대로 합성하고 깊이 쓰기 상태 복원.
  - 학교: 발판 밑면 닫기, 상판 베벨 내부 중복 면 제거, 프로젝터 렌즈 닫힌 입체 구성, 20장 겹친 그림자를 한 장의 부드러운 알파로 교체.
  - 학교 복도 그림도 여러 깊이의 면 대신 한 평면에 순서대로 합성. 나무 끝부분을 포함한 수관도 공유 정점 쿼드로 구성.
  - 공통 학교 렌더러의 선을 열린 교차 평면 대신 닫힌 6쿼드 보로 구성.
  - 시각 비교에서 계단이 평평하게 읽히는 문제를 발견해 밑면의 계단 윤곽을 보존하고, 디딤판 경계 표시를 내려가는 쪽 끝으로 배치. 별도 겹친 상자 없이 연속된 닫힌 구조를 유지.
- 실제 수정 파일:
  - rooms/shared/QuadMesh.h
  - rooms/shared/tests/QuadMeshTests.cpp
  - rooms/shared/tests/QuadRenderTests.cpp
  - rooms/shared/tests/run-quad-mesh.ps1
  - rooms/office/OfficeStairBuilding.h
  - rooms/office/OfficePenroseShowcase.h
  - rooms/office/OfficeCorridorDraw.inc
  - rooms/office/OfficeRoadDraw.h
  - rooms/school/SchoolCorridor.cpp
  - rooms/school/SchoolRoom.cpp
  - rooms/school/SchoolRenderer.cpp
  - rooms/school/SchoolRenderer.h
  - docs/geometry/room-parts-audit.json
  - docs/images/room-geometry-review.png
  - docs/tasks/GEOMETRY-001.md
- 실행한 검증과 결과:
  - `powershell -ExecutionPolicy Bypass -File rooms/shared/tests/run-quad-mesh.ps1`: 16개 생성 메쉬, 4,876쿼드, 실패 0. 경계/비다양체 엣지, 불일치 면 방향, 퇴화/비평면/중복 면, 같은 메쉬 내 공면 면적 중첩 모두 0. 모든 메쉬의 부호 있는 부피 양수.
  - 위 검사기의 숨긴 OpenGL 창: 그림자 중심/가장자리 픽셀과 블렌드·깊이 쓰기 상태 복원 21개 검사 통과. 알파 혼합 누락을 발견해 수정한 후 재검증.
  - 통합 게임 Release 빌드 성공. 회사 `OfficeBlockoutTests` 1,670개 검사 통과, `OfficeTrafficTests` 9,538개 검사 통과. 기존 테스트 스크립트를 build/geometry-check 아래 복사해 IntDir/OutDir만 분리하여 동시 작업의 실행 파일과 PDB 충돌 방지.
  - 학교 `SchoolPreview.vcxproj` Release 빌드 성공, `SchoolPreview.exe --self-test` 1,063개 검사 통과.
  - 학교 `--capture-dir` 및 회사 기존 검사기의 숨긴 창 캡처 완료. 교실/프로젝터, 복도 그림 정면·근접, 실물화 발판, 계단 내려가기·회전, 차량의 펜로즈 정면·측면을 확인. 초기 시점의 연결 및 이동 뒤 분리 상태 검사도 통과.
  - 계단 단독 표면/원본 쿼드 경계 화면을 추가로 확인. 마지막 변경 후 회사·학교·도시 관련 회귀 검사를 재실행.
  - `git diff --check`: 오류 없음. 기존 다른 파일의 CRLF 안내는 내용 오류와 구분.
- 미검증 사항: 전체 월드의 서로 다른 모든 물체 간 교차 검사는 수행하지 않음. 의도된 투영 그림·광원 표면은 열린 2D 표면으로 유지. 원본 Blender/이미지 생성 메쉬와 UV 아틀라스는 해당 코드에서 발견되지 않음.
- 공통 약속 변경 / 영향: 퍼즐 규칙·입력·충돌 인터페이스 변경 없음. 공통 렌더러에 softShadow 함수 추가.
- 커밋 전 상대 기록 확인: 커밋 요청 없음; 커밋 직전 단계 미수행.
- 남은 작업: 사용자의 실제 플레이 감각과 외관 최종 확인. 이번 검증은 자동 조작·숨긴 창 렌더이며 사람이 처음부터 끝까지 직접 플레이한 결과는 아님. Debug 구성은 이번 작업에서 별도 검증하지 않음.
- 로컬 커밋 / 원격 푸시 / main 통합: 모두 미수행, 사용자 요청 없음.

## 날짜별 진행

- 2026-11-30: 사용자가 회사에 이어 학교방도 동일한 정리를 요청. 기존 작업 트리 변경을 보존하며 렌더링 메쉬에 한정해 수정.
- 2026-11-30: 쿼드 생성기, 면 중첩 및 열린 입체 수정, 그림자 혼합 회귀 수정, 계단 경계 시각 보완과 검증 완료.

## 산출물·검증 범위

- [검증 화면](../images/room-geometry-review.png): 위쪽은 학교 교실/실물화 발판, 아래쪽은 회사 계단/차량 초기 펜로즈 시점.
- [메쉬 검사 결과](../geometry/room-parts-audit.json): 전체 월드가 아니라 위 생성기에서 바꾼 16개 대표 메쉬/실제 계단 구성 요소 검사 결과.
- `build/quad-mesh/authored-quads.obj`: 재현 스크립트가 출력하는 검사용 분리 샘플 모음. 모든 `f`가 4정점이며 전체 방 배치나 납품용 통합 에셋이 아님.
- 평면 색상과 실시간 조명/투영을 쓰는 코드 생성 메쉬이므로 이미지 생성 원본의 UV 아틀라스나 베이크 텍스처를 리토폴로지한 작업은 아님. 기존 프로젝터 이미지는 의도된 착시로 보존.
- 쿼드는 생성·편집 단계에 유지하며 OpenGL 3.3의 최종 그리기 단계에서 삼각형 두 개로 변환한다. GPU 삼각형 수가 0이라는 의미가 아님. 그림자·투영 그림·경계 표시는 의도된 단면 쿼드로 유지.
- 물체끼리의 모든 교차/매립과 전체 장면의 모든 깊이 충돌을 증명하는 전수 검사는 아님. 발견한 중복·근접 평면을 수정하고 위 시점에서 확인한 범위다.

## AI 활용

- 요청 요약: 비다양체·면 겹침·납작하거나 뭉개진 형태 등을 점검하고 쿼드로 구성, 학교방에도 적용.
- 사람의 검토·수정: 결과 화면은 사용자 미확인.
- 결과 확인: 수치 검사·자동 퍼즐 검사·렌더 캡처 확인 완료. 사람의 최종 승인 없음.

## 2026-11-30 — 기존 작업 보존 커밋
- 사용자 지시로 현재 파일 전체를 보존한다. 겹친 다른 기능도 유지한다.
- 공유 확인: origin/main TEAM 및 origin/yoon778 B-052.
- 이번 검증: Git 변경 범위 확인. 당시 검증은 위 기록을 참고하며 새 실행 검증은 STRUCTURE-001에서 진행한다.
- 로컬 커밋: 이 기록과 함께 저장. 원격 푸시와 main 통합 미수행.

## 2026-12-04 — 학교·회사·도로 쿼드와 공면 정리

- 김새누·Codex / saenu / 93e27b6. 사용자 설명에 따라 이전 GEOMETRY-001의 작업을 전 구역으로 확장했다. 시야 컬링 추가 변경은 없다. 공식 기획서, TEAM, 협업 규칙, B-063과 GAME-PERF-001을 확인했다.
- 학교 교실 벽과 걸레받이, 준비물장과 통로, 교탁 및 문틀이 포개지는 부분을 잘라 맞췄다. 복도 현관 상부 보 아래에서 기둥이 끝나게 했다. 이동·충돌·프로젝터 좌표는 유지했다.
- 회사 계단실 달의 극점과 세로 이음선을 없애고 큐브 구로 구성했다. 차바퀴 안쪽과 광고판 손잡이, 곡물 저장고, 모형과 실물 공장 지붕, 연필 끝과 스탠드를 닫힌 쿼드로 만들었다. 화살표, 도색, 풀과 나뭇결도 사각면으로 구성했다. 최종 GPU 분할, 프로젝터와 동적 클리핑은 유지한다.
- 학교 고정 좌표 상자 쌍의 같은 방향·동일 평면 양의 면적 중첩이 14건에서 0건으로 줄었다. 반복문과 변수 좌표는 이 숫자에 포함하지 않았다. 생성 메쉬 검사에 바퀴 양쪽, 손잡이, 지붕 2종, 저장고, 조명 갓, 달의 이음선과 극점을 추가했다. git diff --check 통과.
- 사용자 직접 플레이 검증 방침에 따라 Visual Studio 빌드·검사 실행·게임 화면 확인은 하지 않았다. 곡면의 실제 조명과 동적 위치끼리의 접촉은 확인 필요. 인터페이스 사용처는 기존 색상 인수를 유지하며 이동 오프셋만 선택적으로 추가했다. 로컬 커밋, 푸시·main 병합 없음.

### 수정 파일

- project_code/Out_of_Scale/rooms/shared/QuadMesh.h
- project_code/Out_of_Scale/rooms/shared/tests/QuadMeshTests.cpp
- project_code/Out_of_Scale/rooms/school/SchoolRoom.cpp
- project_code/Out_of_Scale/rooms/school/SchoolCorridor.cpp
- project_code/Out_of_Scale/rooms/office/OfficeCarEscape.h
- project_code/Out_of_Scale/rooms/office/OfficeCorridorMoon.inc
- project_code/Out_of_Scale/rooms/office/OfficeDeskScene.h
- project_code/Out_of_Scale/rooms/office/OfficeLitExit.inc
- project_code/Out_of_Scale/rooms/office/OfficeOverlook.h
- project_code/Out_of_Scale/rooms/office/OfficeRoadDraw.h
- project_code/Out_of_Scale/rooms/office/OfficeTrafficDraw.h
- docs/tasks/GEOMETRY-001.md

## 2026-12-04 — 생활관·야외·연병장·내 방 편집 메시와 게임 데이터

- 김새누·Codex / saenu / 611847d. 같은 요청의 Blender 작업. 원본 보존, 편집용 사본 생성과 게임용 데이터 반영 완료. B-063의 한글 설정은 그대로다.
- Blender 5.3에서 실제 사용하는 방 배경·가구와 소품을 모아 검사했다. 내 방은 HomeRoom.cpp의 bedroomMesh 9개 그룹, 군대는 플레이용 첫 장면의 환경과 연병장 배경·일부 소품이다. 옛 전시 모형, 별도 보관 소품, 예시 파일, 사용하지 않는 대체 장면 등은 집계에서 제외했다.
- 같은 조립 단위에서 같은 쪽을 향하는 축 정렬 직사각형이 같은 평면에서 면적으로 포개지는 경우를 X·Y·Z축에 걸쳐 검사했다. 모서리만 닿는 경우는 제외했다. 두께가 있는 부품 끝을 다듬었고 러그·주차선은 교차부 끝을 맞췄다. 긴 주차선을 바닥에 붙이고 시계의 뒤집힌 면을 보정했다.
- [측정 JSON](../geometry/environment-audit.json) 기준 내 방 395쌍, 군대 238쌍, 연병장 280쌍에서 각 0쌍. 편집용 사본을 다시 열어 3,270개 오브젝트 129,128쿼드, 비쿼드 0, 3면 이상 공유 모서리 0, 이웃 면 방향 불일치 0, 퇴화 면 0 확인. 원본의 경계 모서리는 의복 무늬, 지형·식물 카드, 별, 표식 등을 포함한다. 천·선풍기 날 등에 두께를 추가한 뒤에도 열린 모서리 24,776개가 있다. 모든 개체의 완전 밀폐, 비스듬한 면과 동적 물체의 모든 교차를 보장하지 않는다.
- Blender용 쿼드 편집본은 선형 분할과 일부 얇은 표면의 뒷면을 포함한다. 실제 게임은 겹침과 방향 보정 후 추가 편집 분할·두께 처리 전의 경량 데이터를 내보낸다. 정점 반올림으로 면적이 사라진 1,026개 삼각형을 걸러냈다. 세 include의 좌표와 면적 재검사 결과 퇴화 0개. 내 방 22개 범위, 생활관·야외 65개 배치 연속성 및 index_bedroom_props.py --check 통과. 연병장 내 재생성만으로 달라진 무관한 수목·소품 색상은 기존 데이터를 유지했다.
- 원본 UV가 있는 63개 오브젝트의 378면은 전후 영면적·범위 이탈 0개. 이미지 텍스처가 없는 정점색 자산에 새 UV를 생성하지 않았다. 기존 재질의 명암 및 광원 효과를 유지했다. 텍스처 늘어짐과 전체 UV 섬 중첩은 별도 미검증이다.
- Blender QA에서 장롱 상판·몰딩, 벽시계, 연병장 포장과 도색을 검사했다. 첫 검사에서 주차선 4개가 떠 있어 수정했다. 정점색 전용 표본은 UV 필수 옵션을 끄고 다시 검사해 오류 0개. 무작위 색·와이어 상단과 사선 시점 6장 확인. 장롱·벽시계 높이와 땅 밑 기초 높이 경고는 원래 배치다. 연병장 도색 등의 반대 방향 맞닿은 내부 면 52쌍은 개별 부품을 닫아 두기 위해 유지했다.
- 재현은 project_code/Out_of_Scale에서 Blender 백그라운드로 rooms/shared/design/quad_environment.py에 별도 출력 폴더를 준다. 원본 대신 quads 폴더를 입력으로 다시 분할하지 않는다. 기존 단독 exporter만 실행하면 공면 보정이 빠진다. git diff --check 통과. 게임 빌드·실행·체감은 사용자 확인 전. 기록 포함 로컬 커밋, 푸시·통합 없음.

### 수정 파일

- project_code/Out_of_Scale/rooms/shared/design/quad_environment.py
- project_code/Out_of_Scale/rooms/shared/design/mesh_precision.py
- project_code/Out_of_Scale/rooms/home/design/export_geometry.py
- project_code/Out_of_Scale/rooms/home/design/quads/내 방.blend
- project_code/Out_of_Scale/rooms/home/HomeGeometry.inc
- project_code/Out_of_Scale/rooms/home/FinaleBedroomRanges.inc
- project_code/Out_of_Scale/rooms/military/design/export_geometry.py
- project_code/Out_of_Scale/rooms/military/design/quads/군대 방 맵.blend
- project_code/Out_of_Scale/rooms/military/design/quads/연병장.blend
- project_code/Out_of_Scale/rooms/military/MilitaryGeometry.inc
- project_code/Out_of_Scale/rooms/military/ParadeGeometry.inc
- docs/geometry/environment-audit.json
- docs/tasks/GEOMETRY-001.md
