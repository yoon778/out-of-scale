# OFFICE-009 — 트레이 창문과 에임스 방 재기획

## 작업 시작

- 2026-11-27 / 김새누 작업 지원 / `saenu` `f4d9599`.
- 목표는 서류 트레이 확대·축소와 창문을 유지하고, 직접 들어가 상자를 옮기는 에임스 방을 회사의 탈출 퍼즐로 설계하는 것이다.
- 공식 기획서 회사 절, 회사 상세 기획, OFFICE-005·008, 창문·트레이·보관함 코드, 공유 SCHOOL-014와 상대 B-037을 확인했다. 공유 기준은 `origin/main` `33388d3`, `origin/yoon778` `c2d4ade`다. 상대 작업은 내 방 리프트와 기획서 내 방 절이다.
- 범위는 회사 퍼즐의 기획 문서다. 완료 기준은 시작부터 탈출까지 동선, 관찰과 배치의 관계, 실물화와 재시도 조건을 문서화하는 것이다.

## 진행·인계

- 2026-11-27 기획 완료. 창문과 옆 출입문이 하나의 실제 서류 보관실에 연결된다. 같은 상자 두 개를 방 안에서 배치한 뒤 트레이로 돌아가 겉보기 크기를 비교한다. 큰 상자를 실물화하고 높은 출구 앞에 옮겨 밟는 안을 정리했다.
- 기존 문서에서 복사실·자료실·회의실·갤러리의 상세 구현은 이전 구성으로 남겼다. 새 동선은 회사를 나가는 높은 출구까지 이어진다. 겉보기 크기 비율, 상자 배치 여유, 출구 단차는 재기획에서 제안한 설계값이다.
- 수정 파일은 `illusion-escape-game-plan.md`, `docs/office-room-design.md`, 이 기록이다.
- 원본 상자와 실물화 결과의 예시 높이, 현재 점프 수치, 문서 링크와 인코딩을 확인했다. 새 방의 기울기와 시야, 트레이 우회 방지, 점프 성공 간격 및 첫 플레이는 블록아웃 확인 대상이다.
- 공통 조작·API와 내 방 코드는 기존 연결을 사용한다. 상대 담당과 겹치는 기획서 절은 내 방 부분이며 이번 수정 범위는 회사 부분과 이를 가리키는 공통 설명이다.
- 구현·빌드·실행, 커밋·푸시·main 통합은 미수행이다.

## AI 활용

- 사용자는 회사방을 처음부터 다시 기획하되 트레이로 창문을 보는 흐름과 에임스 방을 유지하고, 같은 상자를 직접 배치·실물화해 탈출하도록 지정했다. AI는 보관실 내부의 높은 출구, 두 상자의 겉보기 높이 비교, 막힌 실물화 재시도를 구체화했다. 세부 동선과 수치의 사용자 검토는 미확인이다.

## 2026-11-27 구현·검증

- 사용자 요청으로 위 재기획을 실제 회사에 적용했다. 김새누 작업 지원, `saenu` `f4d9599` 기준. 최신 공유 `origin/main` `33388d3`, `origin/yoon778` `c2d4ade`와 B-037을 확인했다.
- 서류 트레이의 원근 배치, 낙하 확대, 실제 세 단 충돌을 재사용했다. 창문과 옆 출입문은 동일한 보관실을 보여 준다. 비스듬한 뒷벽·경사진 바닥에 파일 선반, 서류 분류 구역, 게시판, 형광등을 놓았다.
- 같은 크기의 상자 두 개를 보관실에서 직접 배치한다. 창문에서 두 원본의 겉보기 크기 비율로 큰 쪽을 원래 위치에서 실물화한다. 잘못 키운 상자는 창문의 E 동작으로 원래 크기로 복구한다. 확대 크기는 운반 중 유지되며, 출구를 통과하면 기존 내 방으로 전환한다.
- 수정 파일은 `rooms/office/OfficeRoom.h`, `OfficeAmes.inc`, `OfficePuzzles.inc`, `rooms/office/tests/OfficePuzzleTests.cpp`, `OfficeBlockoutTests.cpp`, `rooms/office/README.md`, `docs/office-room-design.md`, `illusion-escape-game-plan.md`, 이 기록이다.
- Release·Debug 팀 프로젝트 빌드와 숨김 OpenGL 회사 통합 검사 각각 114개 통과. 트레이 축소·확대, 세 단과 시점 제한, 방 안 경사·외벽 충돌, 원본 배치, 크기 비교·실물화·복구, 확대 상자 운반, 출구 점프 및 내 방 자동 전환을 확인했다. 결과 화면은 `build/office-blockout/Release/integrated-route/`에 있다.
- 사람의 첫 플레이 난이도와 조작감은 미확인이다. 공용 Player·입력과 타 담당 방 코드는 기존 연결을 사용한다. 내 방 모형에 새 회사 구조를 반영하는 작업은 이번 회사 스테이지 범위 밖이다. 커밋·푸시·main 통합 미수행.

## 2026-11-27 퍼즐 재시험

- 사용자 요청에 따라 창문 시야에서 기준 상자가 가려진 경우, 서류장과 겹치는 내려놓기, 출구에 닿기에는 높이가 부족한 실물화를 검사 경로에 추가했다. 상자 소실 없이 회수·복구·재배치한 뒤 내 방까지 전환했다. 작은 결과의 높이 한계는 기존 점프 수치와 비교했다.
- Release 퍼즐 전용 128개, Release·Debug 통합 각각 148개 통과. 기본 Debug 링크 대상은 실행 중인 게임이 사용 중이어서 테스트 빌드 출력만 `build/office-blockout/Debug/isolated-team/`으로 돌렸다.
- 수정 범위는 `rooms/office/tests/OfficePuzzleTests.cpp`, `rooms/office/README.md`, `docs/office-room-design.md`와 이 기록이다. 첫 플레이 체감 난이도와 조작감은 미확인이다. 커밋·푸시·main 통합 미수행.

## 2026-11-27 상자 반입·반출과 복사실 출구

- 사용자 요청으로 두 상자와 `EXIT`를 복사실로 옮겼다. 두 상자를 반입대에서 하나씩 보관실로 운반해 배치한다. 창문에서 실물화한 상자를 같은 출입문으로 회수해 복사실의 높은 턱을 넘는다.
- 출입문을 폭 2.32m로 넓혔다. 보관실은 부드러운 바닥 명암, 낮춘 천장 기울기, 파일 선반과 분류대, 벽 하부 띠로 정돈했다. 복사실의 유리 칸막이는 트레이 작업 구역과 출구 통로를 구분한다.
- Release·Debug 통합 검사 각각 186개 통과. 실제 집기·놓기와 문 통과, 정상 크기 보존, 작은 실물화와 시야 실패의 재시도, 출구에 트레이를 놓는 우회 차단, 출구 점프와 내 방 전환을 확인했다. 화면은 `build/office-blockout/Release/integrated-route/`에 저장했다.
- 변경 파일은 `rooms/office/OfficeAmes.inc`, `OfficePuzzles.inc`, `OfficeRoom.h`, `rooms/office/tests/OfficePuzzleTests.cpp`, `OfficeBlockoutTests.cpp`, `rooms/office/README.md`, `docs/office-room-design.md`, `illusion-escape-game-plan.md`와 이 기록이다.
- 공용 조작과 내 방 전환을 사용한다. 상대 담당 B-037 코드 수정 없음. 사람의 첫 플레이와 연출 체감은 미확인이다. 커밋·푸시·main 통합 미수행.

## 2026-11-27 에임스 방 정면 착시 강화

- 사용자가 착시가 약하게 느껴진다고 피드백했다. 트레이 관찰점에서 A·B 표지판과 뒷벽 테두리가 같은 크기로 나란히 보이도록 원근 역투영으로 배치했다. 폭 2.18m의 창틀과 올린 창턱이 가까운 바닥과 받침대 앞면의 깊이 단서를 가린다.
- 관찰점에서 약 3.09m와 8.38m 떨어진 분류대의 높이를 조정해 같은 상자의 앞면 밑선이 정면에서 나란히 보이도록 했다. 화면상 상자 높이 차이는 약 2.7배다. 높은 분류대는 최초 표면 접촉점을 찾아 E로 상자를 놓을 수 있게 했다.
- 실물화 전 같은 배치의 상자를 두 시점에서 `04-depth-illusion`과 `04a-room-side`로 캡처했다. Release·Debug 통합 검사 각각 198개 통과. 원본 치수와 투영 정렬, 숨겨진 기준 상자, 약한 실물화 복구, 높은 받침대 집기·놓기, 반입부터 복사실 탈출까지 확인했다.
- 수정 파일은 `rooms/office/OfficeAmes.inc`, `OfficePuzzles.inc`, `tests/OfficePuzzleTests.cpp`, `README.md`, `docs/office-room-design.md`와 이 기록이다. 창턱과 분류대 위치는 이번 연출을 위해 조정했다. 사람의 착시 체감과 첫 플레이는 미확인이다. 상대 담당 코드 수정, 커밋·푸시·main 통합 미수행.

## 2026-11-27 창문 확대 연출 완화

- 사용자 요청에 따라 보관실을 직사각형으로 정리하고, 바닥·천장·서류 선반·두 분류대를 수평으로 놓았다. 두 분류대에 원본을 한 개씩 배치하면 창문 쪽으로 다가오는 위치에 따라 왼쪽 상자의 화면 표시가 최대 10%까지 부드럽게 커진다. 물체의 물리 치수와 위치는 E 실물화에서 바뀐다.
- 확대 연출과 실물화 크기를 고정값으로 정했다. 실물화한 높이는 약 1.05m로, 기존 2.05m 복사실 출구에 쓸 수 있다. 분류대 가장자리에서 큰 상자가 걸리면 원본을 다시 배치한다.
- Release·Debug 회사 통합 검사 각각 217개 통과. 평평한 보관실, 같은 방과 창문 시점의 크기 차이, 좌우 이동 중 서서히 변하는 크기, 오배치·가림·공간 부족, 반입·실물화·복구·반출·출구 점프를 확인했다. 숨김 OpenGL 화면을 확인했다. 첫 플레이의 연출 체감은 미확인이다.
- 변경 파일은 `rooms/office/OfficeAmes.inc`, `OfficePuzzles.inc`, `OfficeRoom.h`, `tests/OfficePuzzleTests.cpp`, `tests/OfficeBlockoutTests.cpp`, `README.md`, `docs/office-room-design.md`, `illusion-escape-game-plan.md`와 이 기록이다. 공용 입력과 상대 담당 방 코드 수정, 커밋·푸시·main 통합 미수행.

## 2026-11-27 에임스 방 복원과 창문 관찰 시점

- 사용자 정정에 따라 실제 경사 바닥과 대각선 뒷벽, 깊이가 다른 분류대, 정면에 맞는 A·B 표지판을 복원했다. 트레이 위 창문을 볼 때 렌더 카메라가 기준 관찰점으로 부드럽게 이동하고 최대 12% 확대된다. 시선을 돌리거나 자리를 벗어나면 일반 시점으로 이어진다.
- 상자 렌더링에 별도 크기 보정을 주지 않고 원근으로 겉보기가 달라지도록 했다. 조준과 실물화는 화면에 사용하는 관찰점을 공유한다. 대표 배치의 실제 실물화 높이는 약 1.03m다.
- Release·Debug 통합 검사 각각 229개 통과. 창문 시점의 전환과 이탈, 방 안의 실제 경사와 외벽 충돌, 상자 치수와 정면 투영, E 실물화·복구, 반출과 복사실 탈출을 확인했다. 실제 게임 시야각의 숨김 OpenGL 화면을 확보했다. 사람의 착시 체감은 미확인이다.
- 수정 파일은 `rooms/office/OfficeAmes.inc`, `OfficePuzzles.inc`, `OfficeRoom.h`, `tests/OfficePuzzleTests.cpp`, `tests/OfficeBlockoutTests.cpp`, `README.md`, `docs/office-room-design.md`, `illusion-escape-game-plan.md`와 이 기록이다. 공용 카메라·입력과 상대 담당 방 코드는 기존 API를 사용했다. 커밋·푸시·main 통합 미수행.

## 2026-11-27 보관실 깊이와 분류대 재배치

- 사용자 피드백에 따라 트레이 위 관찰점에서 A·B 분류대까지의 거리를 약 3.09m·8.38m에서 5.15m·13.95m로 늘렸다. 방의 가로를 10.8m에서 15.9m로 넓히고, 창문 앞을 비워 왼쪽 분류대와 오른쪽 뒤 분류대 사이로 운반할 수 있게 했다.
- 경사 바닥, 대각선 뒷벽, 표지판과 몰딩을 새 깊이에 맞췄다. 창문에서 두 상자 앞쪽 밑선과 A·B 표지판이 정렬되고, 대표 겉보기 비율은 약 2.7배다. 진입부 경사 메시를 나눠 바닥 형상과 보행 높이를 가깝게 맞췄다.
- Release·Debug 통합 검사 각각 235개 통과. 넓어진 통로, 먼 분류대 도달과 운반, 뒷벽 충돌, 창문 투영, 실물화한 상자 반출과 내 방 자동 전환을 확인했다. 창문과 방 안의 실제 OpenGL 화면을 확보했다. 사람이 보는 공간감과 착시 체감은 미확인이다.
- 수정 파일은 `rooms/office/OfficeAmes.inc`, `rooms/office/tests/OfficePuzzleTests.cpp`, `OfficeBlockoutTests.cpp`, `rooms/office/README.md`, `docs/office-room-design.md`와 이 기록이다. 공용 입력과 상대 담당 방 코드 수정, 커밋·푸시·main 통합은 미수행이다.

## 2026-11-27 경사 바닥 착지 수정

- 사용자 보고는 맵 일부에서 바닥으로 빠진다는 내용이었다. 로컬 회사방 `saenu` `f4d9599` 작업 트리의 보관실 `(u=9.72, v=13.40)` 부근에서 왼쪽 오르막으로 이동하면서 착지하는 사례를 재현했다. 사용자가 발견한 정확한 위치는 미확인이다.
- 최소 재현은 발이 바닥 위 4mm에 있을 때 왼쪽으로 약 6.7cm, 아래로 6cm 이동하는 한 프레임이다. 예상 눈높이 `0.487248`, 실제 `0.412108`, 접지 실패가 두 번 동일했다. 실제 점프의 이동량을 적용한 검사도 35·74·129fps에서 지면을 통과했다.
- 경사가 연속일 때 서브스텝 시작과 끝의 바닥 높이를 함께 비교한다. 이동과 낙하가 같은 서브스텝에서 발생해도 발이 바닥을 가로지르면 접지한다.
- 수정 파일은 `rooms/office/OfficeRoom.h`, `rooms/office/tests/OfficeBlockoutTests.cpp`, `rooms/office/README.md`, `docs/office-room-design.md`와 이 기록이다. 수정 전 Release 257개 중 5개 실패, 수정 후 Release·Debug 각각 257개 통과. 30~144fps 중 9개 조건의 오르막 점프와 기존 회사 탈출 동선을 검사했다.
- 공용 Player·입력과 상대 담당 방 코드는 기존 구성을 사용한다. 커밋·푸시·main 통합 미수행.

## 2026-11-27 시선 유지로 자동 실물화

- 사용자 승인에 따라 두 분류대에 상자를 올리고 창문에서 크게 보이는 상자를 약 0.7초 바라보면 자동으로 실물화한다. 약 0.55초 동안 상자 밑면을 고정하고 모델과 이동 충돌에 같은 실제 크기를 적용한다. 완료 크기는 기존 원근 비율로 계산하며, 집어 복사실 출구의 발판으로 옮길 수 있다.
- 짧은 시선과 첫 확대 전에 고개를 돌리는 동작, 기준 상자 가림, 잘못된 배치에서는 원래 크기를 유지한다. 분류대에 여유가 부족하면 상자를 안쪽으로 옮기라는 힌트를 표시한다. 진행 중에는 집거나 복구할 수 없고, 완료 후 E로 원본 복구가 가능하다. 복구 후에는 시선을 떼고 다시 바라보면 실물화한다.
- Release·Debug 통합 검사 각각 266개 통과. E를 누르지 않는 시선 유지, 발판과 밑면 고정, 중간 크기의 실제 착지, 복구 후 시선 재시작, 출구 통과와 내 방 전환을 확인했다. 사람의 타이밍 체감은 미확인이다.
- 수정 파일은 `rooms/office/OfficePuzzles.inc`, `OfficeRoom.h`, `tests/OfficePuzzleTests.cpp`, `README.md`, `docs/office-room-design.md`, `illusion-escape-game-plan.md`와 이 기록이다. 공용 입력과 상대 담당 방 코드 수정, 커밋·푸시·main 통합 미수행.

## 2026-11-27 상자 확대 속도 조정

- 김새누 담당 `saenu` 로컬 구현 및 검증 완료. 사용자 보고에 따라 기존 0.55초 확대를 1.8초로 늘리고, 처음부터 크기가 변하면서 끝으로 갈수록 부드럽게 감속하도록 보간을 조정했다. 시선 유지 0.7초 뒤 자동으로 시작한다.
- Release·Debug 팀 프로젝트 빌드 성공 및 숨김 OpenGL 통합 검사 각각 270개 통과. 확대 후 약 0.2·0.65·1.15초에 실제 크기가 단계적으로 달라지고, 중간 크기에 착지하며, 회수 후 출구 발판으로 쓸 수 있음을 검증했다. 같은 창문 시점의 전후 비교는 `build/office-blockout/Release/integrated-route/archive-growth-stages.png`에 저장했다. 변경 후 직접 플레이 체감은 미확인이다.
- 수정 파일은 `rooms/office/OfficePuzzles.inc`, `rooms/office/tests/OfficePuzzleTests.cpp`, `rooms/office/README.md`, `docs/office-room-design.md`와 이 기록이다. 공용 입력과 상대 담당 방에 영향 없음. 커밋·푸시·main 통합 미수행.

## 2026-11-27 보관실 퇴실 시 자동 실물화

- 김새누 담당 `saenu` 로컬 구현 및 검증 완료. 사용자 요청에 따라 두 분류대에 배치한 뒤 옆 출입문을 통해 복사실로 나올 때 가까운 상자가 자동으로 1.8초 동안 커진다. 확대 크기는 에임스 방의 기존 창문 관찰점에서 계산한다. 첫 퇴실 전에는 원래 크기이고, 다음에 창문을 보면 커진 상자를 발견한다. 창문에서 E로 원래 크기로 복구하면 다시 퇴실할 때 커진다.
- Release·Debug 팀 프로젝트 빌드 성공 및 숨김 OpenGL 통합 검사 각각 281개 통과. 문 밖 경계를 통과하기 전 대기와 반대 방향 통과, 창문 조준, 잘못된 배치에서는 실물화가 시작되지 않음을 확인했다. 정상 퇴실 때 시선과 입력 없이 확대되고, 실제 충돌·회수·출구 발판·내 방 전환까지 확인했다. 변경 후 직접 플레이 체감은 미확인이다.
- 수정 파일은 `rooms/office/OfficeRoom.h`, `rooms/office/OfficePuzzles.inc`, `rooms/office/tests/OfficePuzzleTests.cpp`, `rooms/office/README.md`, `docs/office-room-design.md`, `illusion-escape-game-plan.md`와 이 기록이다. 공용 입력과 상대 담당 방에 영향 없음. 커밋·푸시·main 통합 미수행.

## 2026-11-27 창턱 뒤에서 실물화

- 김새누 담당 `saenu` 로컬 구현 및 검증 완료. 사용자 승인에 따라 자동 실물화를 트레이를 오르는 높이와 깊이에 연동했다. 창턱을 2.43m에서 2.80m로 높여 낮은 두 단에서 양쪽 상자를 가리고, 낮은 단 사이를 점프해 시야가 잠깐 높아져도 복사실 쪽 창문에서는 상자 표시를 완료까지 보류한다. 마지막 단에 이르면 실제 확대 크기가 확정된다.
- 두 상자의 크기 변화 알림과 창문 E 복구를 제거했다. 중간에 트레이를 벗어나면 크기를 되돌린다. 잘못된 배치 힌트는 기존 창문에서 제공한다.
- Release·Debug 팀 프로젝트 빌드 및 숨김 OpenGL 통합 검사 각각 269개 통과. 낮은 두 단에서의 창턱 가림, 점프 시 가림을 실제 렌더 픽셀로 검사했고 마지막 단 공개, 확대 알림 제거, 확대 상태로 회수 후 출구 발판 사용과 내 방 전환을 확인했다. 직접 플레이 체감은 미확인이다.
- 수정 파일은 `rooms/office/OfficeAmes.inc`, `rooms/office/OfficePuzzles.inc`, `rooms/office/OfficeRoom.h`, `rooms/office/tests/OfficePuzzleTests.cpp`, `rooms/office/README.md`, `docs/office-room-design.md`, `illusion-escape-game-plan.md`와 이 기록이다. 공용 입력과 상대 담당 방에 영향 없음. 커밋·푸시·main 통합 미수행.

## 2026-11-27 서류 보관실 장식

- 김새누 담당 `saenu` 로컬 구현 및 검증 완료. 큰 A·B 게시물을 작은 분류 표찰로 바꾸고, 서랍형 분류대, 서류 선반, 보조 캐비닛, 벽 게시판과 몰딩, 천장 조명과 줄눈을 배치했다. 상자가 창문에서 잘 보이도록 분류대 위를 비우고, 추가 수납은 운반 통로 바깥에 뒀다.
- Release·Debug 팀 프로젝트 빌드 및 숨김 OpenGL 통합 검사 각각 270개 통과. 방 안, 안쪽 선반, 마지막 단 화면을 확인했다. 첫 화면 검토에서 발견한 선반 옆면의 겹침은 선반판을 기둥 안쪽에 끼워 수정했다. 시야 가림과 상자 배치·확대·반출·출구 사용도 통합 검사에서 확인했다. 사용자 직접 플레이 검토는 미확인이다.
- 수정 파일은 `rooms/office/OfficeAmes.inc`, `rooms/office/tests/OfficePuzzleTests.cpp`, `rooms/office/README.md`, `docs/office-room-design.md`와 이 기록이다. 공용 입력과 상대 담당 방에 영향 없음. 커밋·푸시·main 통합 미수행.

## 2026-11-27 분류대와 트레이 배치 허용 범위 보정

- 김새누 담당 `saenu` 로컬 구현 및 검증 완료. 사용자 보고는 창문에서 봐도 확대되지 않는다는 내용이었다. 기존 로컬 코드에서 A 상자를 중심보다 0.38m 왼쪽에 둔 경우, B 상자를 기준보다 0.52m 앞에 둔 경우, 트레이를 뒤로 옮기거나 더 낮게 둔 경우를 각각 두 번 재현했다. 각 사례에서 양쪽 상자가 분류대에 올라 있고 트레이에 접지했는데도 실제 배율이 1.0에 머물렀다. 사용자의 정확한 배치는 미확인이다.
- 빈 상판에 놓는 원본 상자는 미리보기와 실제 배치를 관찰용 위치에 맞춘다. 원본이 두 분류대에 지지되는지로 판단하며, 이미 한쪽으로 놓인 상자는 중심과 밑면을 제자리에 두고 확대된 가장자리만 분류대 밖으로 나갈 수 있게 했다. 트레이는 마지막 단이 창문 앞 관찰 범위에 닿으면 작동한다.
- 재현한 네 배치 모두 수정 전 확대되지 않았고 수정 후 배율 2.61~2.71로 확대됐다. Release·Debug 팀 프로젝트 빌드와 숨김 OpenGL 통합 검사 각각 249개 통과. 두 분류대의 빗나간 조준을 적용한 배치부터 마지막 단 공개, 회수, 출구 발판 사용과 내 방 전환까지 확인했다. 사용자 직접 플레이 검토는 미확인이다.
- 수정 파일은 `rooms/office/OfficeAmes.inc`, `rooms/office/OfficePuzzles.inc`, `rooms/office/tests/OfficePuzzleTests.cpp`, `rooms/office/README.md`, `docs/office-room-design.md`와 이 기록이다. 공용 입력과 상대 담당 방에 영향 없음. 커밋·푸시·main 통합 미수행.

## 2026-11-27 조명 비교와 보관실 출입 퍼즐

- 김새누 담당 `saenu` 로컬 구현 및 검증 완료. 두 분류대에 고정된 같은 규격의 스탠드 조명을 배치했다. 첫 창문에서는 조명이 크기가 달라 보이고 사이에 출입 번호가 있다. 문 옆 키패드에 입력해 장면 안의 잠긴 문을 열면, 가까이에서 조명 두 개가 같은 규격임을 비교할 수 있다. 상자는 각각 조명 옆의 빈 상판에 놓는다.
- 출입문은 마지막 단에서 창문 너머 게시물을 확인한 뒤 올바른 번호를 입력하면 열린다. 입력 등은 키 입력과 오답을 표시하고, 오답은 초기화 후 재입력할 수 있다. 열린 문으로 확대 상자를 회수한다.
- Release·Debug 빌드 및 숨김 OpenGL 통합 검사 각각 260개 통과. 창문을 보기 전 올바른 번호를 알아도 입장할 수 없는 경우, 오답과 재입력, 문이 열린 뒤 상자 반입·실물화·반출·출구 사용을 확인했다. 캡처에서 창문 기준 조명 높이는 73/30픽셀이고, 같은 거리·각도에서 두 조명 모두 284픽셀이다. 비교 화면은 `build/office-blockout/Release/integrated-route/ames-lamp-comparison.png`에 저장했다. 첫 플레이에서 연상을 통해 해법을 발견하는지는 미확인이다.
- 수정 파일은 `rooms/office/OfficeAmes.inc`, `rooms/office/OfficePuzzles.inc`, `rooms/office/OfficeRoom.h`, `rooms/office/tests/OfficePuzzleTests.cpp`, `rooms/office/tests/OfficeBlockoutTests.cpp`, `rooms/office/README.md`, `docs/office-room-design.md`, `illusion-escape-game-plan.md`와 이 기록이다. 공용 입력과 상대 담당 방에 영향 없음. 커밋·푸시·main 통합 미수행.

## 2026-11-27 관찰창 기준선과 이동식 스탠드

- 김새누 담당 `saenu` 로컬 구현 및 검증 완료. 기존 화면에서는 받침 높이와 주변 소품이 깊이 차이를 드러냈다. 좌우 분류대 틀을 같은 관찰점에서 역투영해 배치하고, 조명 받침과 벽 하단 띠를 나란히 맞췄다. 반복 조명과 선반을 입구와 벽 쪽으로 옮겼고, 마지막 단에서 창문으로 다가갈 때 관찰점 보정이 유지되는 범위를 넓혔다.
- 조명은 둥근 갓과 황동색 기둥을 새로 모델링했다. 두 조명은 같은 실제 치수를 가진 이동 물체다. E로 집어서 다른 위치에 내려놓거나 가구 받침에 다시 올릴 수 있다.
- Release·Debug 빌드와 숨김 OpenGL 통합 검사 각각 280개 통과. 검사 경로에서 스탠드를 옮긴 뒤 원래 받침에 다시 놓고 상자 회수 및 탈출까지 확인했다. 정면 1280×800 캡처에서 두 틀의 너비는 190픽셀로 같고, 스탠드 받침 밑선은 1픽셀 차이였다. 창문과 모델 캡처는 `build/office-blockout/Release/integrated-route/ames-aligned-window-and-lamp.png`다. 착시와 조작감의 사용자 검토는 미확인이다.
- 수정 파일은 `rooms/office/OfficeAmes.inc`, `rooms/office/OfficePuzzles.inc`, `rooms/office/OfficeRoom.h`, `rooms/office/tests/OfficePuzzleTests.cpp`, `rooms/office/tests/OfficeBlockoutTests.cpp`, `rooms/office/README.md`, `docs/office-room-design.md`, `illusion-escape-game-plan.md`와 이 기록이다. 공용 입력과 상대 담당 방에 영향 없음. 커밋·푸시·main 통합 미수행.

## 2026-11-27 관찰창 개폐와 고정 시점

- 김새누 담당 `saenu` 로컬 구현 및 검증 완료. 기존 창문에 불투명 미닫이 덧창을 추가했다. 마지막 단에 발을 디디고 E를 누르면 열리며, 연출이 끝날 때 카메라의 위치와 방향이 정면 관찰점에 고정된다. 관찰 중에는 조준점 없이 같은 구도로 착시를 볼 수 있고, E로 닫으면 기존 위치와 방향에서 조작을 재개한다.
- 출입 번호는 덧창을 완전히 열어야 관찰한 것으로 처리한다. 가까운 상자는 트레이를 오르는 동안 닫힌 창문 뒤에서 커진다. 고정 시점에 먼 상자까지 들어오도록 창턱을 2.80m에서 2.76m로 낮췄다. 창문 개폐 비교 화면은 `build/office-blockout/Release/integrated-route/ames-shutter-observation.png`다.
- Release·Debug 빌드와 숨김 OpenGL 통합 검사 각각 291개 통과. 실제 게임 루프에서 E 개폐, 관찰 중 W·점프·마우스 입력 차단, 닫은 뒤 원래 시선 복귀, 창문을 열기 전 출입 번호 차단, 관찰 화면의 작은 기준 상자 픽셀, 상자 회수와 내 방 전환을 확인했다. 직접 플레이에서의 착시 체감은 미확인이다.
- 수정 파일은 `project_code/Out_of_Scale/main.cpp`의 회사 전용 입력과 조준점 분기, `rooms/office/OfficeAmes.inc`, `rooms/office/OfficePuzzles.inc`, `rooms/office/OfficeRoom.h`, `rooms/office/tests/OfficePuzzleTests.cpp`, `rooms/office/tests/OfficeBlockoutTests.cpp`, `rooms/office/README.md`, `docs/office-room-design.md`, `illusion-escape-game-plan.md`와 이 기록이다. 공용 인터페이스와 상대 담당 방에 영향 없음. 커밋·푸시·main 통합 미수행.

## 2026-11-27 관찰창 스탠드 크기 대비 강화

- 김새누 담당 `saenu` 로컬 구현 및 검증 완료. 사용자의 크기·모서리 배치 지적에 따라 스탠드를 약 0.65m에서 1.24m로 둘 다 키워 각 A·B 틀의 중심에 배치했다. 스탠드의 깊이를 약 3.75m와 14.40m로 벌리고, 받침 높이와 축을 다시 맞췄다. 가까운 스탠드 갓이 표찰을 가리지 않도록 표찰 높이를 올렸다.
- 1280×800 실제 관찰창 픽셀에서 스탠드 높이 차이가 74/30px에서 227/58px로 바뀌었다. 같은 크기를 다른 깊이에 두어 만든 겉보기 높이 비율은 약 3.9배다. 전후 캡처는 `build/office-blockout/Release/integrated-route/ames-lamp-contrast.png`다.
- Release·Debug 빌드 및 숨김 OpenGL 통합 검사 각각 300개 통과. 스탠드 두 개를 집고 받침에 다시 놓은 뒤 상자 실물화, 회수 및 내 방 전환을 확인했다. 가까운 스탠드를 제자리에 두면 커진 상자의 일부와 화면에서 겹치므로 필요할 때 E로 옮길 수 있다. 직접 플레이에서의 착시 체감은 미확인이다.
- 수정 파일은 `rooms/office/OfficeAmes.inc`, `rooms/office/OfficePuzzles.inc`, `rooms/office/tests/OfficePuzzleTests.cpp`, `rooms/office/tests/OfficeBlockoutTests.cpp`, `rooms/office/README.md`, `docs/office-room-design.md`와 이 기록이다. 공용 코드와 상대 담당 방에 영향 없음. 커밋·푸시·main 통합 미수행.

## 2026-11-27 스탠드 자리 교체와 보관실·운반 시야

- 김새누 담당 `saenu` 로컬 구현 및 검증 완료. 스탠드를 상자와 같은 A·B 분류대 상판 중앙에 두고, 스탠드를 옮겨 자리가 비면 상자를 그 위치에 놓게 했다.
- 보관실을 수평 바닥과 천장, 직각 벽으로 바꿨다. 두 스탠드의 실제 크기와 깊이는 같다. 창문 관찰 화면에서만 A·B 스탠드가 서로 다른 크기로 보인다. A에 놓은 상자는 2.7배로 실물화한다. 실물화한 상자를 들면 실제 크기를 유지하며 화면 오른쪽 아래에 위치한다.
- 팀 프로젝트 Release·Debug 빌드와 숨김 OpenGL 통합 검사 각각 272개 통과. 양쪽 상판 점유와 교체, 수평 바닥과 벽 충돌, 창문과 방 안 화면, 운반 중 상자의 윗면이 중앙 시야 아래에 있는지, 출구 발판과 내 방 전환을 확인했다. 실제 렌더 화면은 `build/office-blockout/Release/integrated-route/office-window-room-carry.png`에 저장했다. 사용자 직접 플레이 검토는 미확인이다.
- 수정 파일은 `rooms/office/OfficeAmes.inc`, `rooms/office/OfficePuzzles.inc`, `rooms/office/OfficeRoom.h`, `rooms/office/tests/OfficePuzzleTests.cpp`, `rooms/office/tests/OfficeBlockoutTests.cpp`, `rooms/office/README.md`, `docs/office-room-design.md`, `illusion-escape-game-plan.md`와 이 기록이다. 공용 코드와 상대 담당 방에 영향 없음. 커밋·푸시·main 통합 미수행.

## 2026-11-27 보관실 벽과 천장 비대칭

- 김새누 담당 `saenu` 로컬 구현 및 검증 완료. 창문 착시의 개연성을 위해 A 분류대 쪽 뒷벽을 0.78m 앞으로 두고 같은 구역의 천장을 0.34m 낮췄다. 바닥과 자유 시점은 평소와 같고, 벽과 천장 단차에서만 두 구역의 비례 차이가 드러난다. 벽 마감과 조명, 표지판 위치, 충돌 및 물건 배치 경계를 새 구조에 맞췄다.
- 팀 프로젝트 Release·Debug 빌드와 숨김 OpenGL 통합 검사 각각 274개 통과. 두 뒷벽과 벽 단차의 충돌, 수평 바닥, 창문 착시, 스탠드 교체, 확대 상자 운반과 내 방 전환을 확인했다. 보관실 내부와 창문 화면을 `build/office-blockout/Release/integrated-route/office-asymmetric-room.png`에 저장했다. 공간 인상에 대한 사용자 직접 플레이 검토는 미확인이다.
- 수정 파일은 `rooms/office/OfficeAmes.inc`, `rooms/office/OfficePuzzles.inc`, `rooms/office/tests/OfficeBlockoutTests.cpp`, `rooms/office/README.md`, `docs/office-room-design.md`, `illusion-escape-game-plan.md`와 이 기록이다. 공용 코드와 상대 담당 방에 영향 없음. 커밋·푸시·main 통합 미수행.

## 2026-11-27 사다리꼴 보관실과 창문 기준선

- 김새누 담당 `saenu` 로컬 구현 및 검증 완료. 에임스 방 특유의 구조가 보이도록 약 12도 사선 뒷벽과 양 끝 높이 차이 약 39cm의 천장을 만들었다. 바닥은 수평으로 두고 자유 시점과 상자 동선은 유지했다. 실제 뒷벽과 천장 가까이에 기존 상자형 충돌을 맞췄다.
- 사선 벽의 표지판과 천장 경계는 창문의 고정 관찰점에서 수평이 되도록 배치했다. 1280×800 캡처에서 두 표지판 윗선은 각각 313px, 표지판 위쪽 천장 경계는 각각 295px였다. 스탠드 크기 대비는 고정 관찰 화면에서 강조한다. 두 시점 캡처는 `build/office-blockout/Release/integrated-route/office-ames-room.png`다.
- Release·Debug 빌드와 숨김 OpenGL 통합 검사 각각 275개 통과. 사선 뒷벽 정면·측면 충돌, 수평 바닥, 창문, 스탠드 교체, 상자 실물화·운반·탈출을 확인했다. 공간 인상에 대한 사용자 직접 플레이 검토는 미확인이다.
- 수정 파일은 `rooms/office/OfficeAmes.inc`, `rooms/office/tests/OfficeBlockoutTests.cpp`, `rooms/office/tests/OfficePuzzleTests.cpp`, `rooms/office/README.md`, `docs/office-room-design.md`, `illusion-escape-game-plan.md`와 이 기록이다. 공용 코드와 상대 담당 방에 영향 없음. 커밋·푸시·main 통합 미수행.

## 2026-11-27 관찰창 스탠드 크기 차이 완화

- 김새누 담당 `saenu` 로컬 구현 및 검증 완료. 창문에서 두 스탠드가 과장돼 보인다는 검토를 반영해 A·B 표시 배율을 2.00·0.52에서 1.20·0.84로 조정했다. 받침 위치, 실제 크기와 충돌, 사다리꼴 구조, 상자 실물화 규칙은 동일하다.
- 1280×800 동일 구도에서 스탠드 중앙의 표시 높이를 전후 비교했다. A·B 높이는 199·52px에서 120·84px로 바뀌었다. 비교 캡처는 `build/office-blockout/Release/integrated-route/office-lamp-contrast-softened.png`다. 새 대비의 사용자 직접 플레이 검토는 미확인이다.
- Release·Debug 빌드와 숨김 OpenGL 통합 검사 각각 275개 통과. 창문 개폐, 상판 교체, 상자 확대·운반·탈출을 확인했다.
- 수정 파일은 `rooms/office/OfficePuzzles.inc`, `rooms/office/README.md`, `docs/office-room-design.md`와 이 기록이다. 상대 담당의 B-039는 공용 오디오 작업이고 회사 퍼즐 수정과 겹치지 않는다. 커밋·푸시·main 통합 미수행.

## 2026-11-27 스탠드 실루엣과 크기 비율

- 김새누 담당 `saenu` 로컬 구현 및 검증 완료. 높이 차이만 눈에 띄고 대비가 약해졌다는 검토를 반영했다. 두 스탠드의 갓을 넓히고 하단 테두리를 보강했다. 받침도 넓혀 상판에서 폭 차이가 보이도록 했다. 실제 두 스탠드는 같은 모델과 치수를 사용하고 받침과 충돌 범위를 새 모델에 맞췄다.
- 창문에서만 A·B에 각각 1.36·0.72배를 같은 비율로 가로·세로·깊이에 적용한다. 1280×800 관찰 화면에서 A·B 높이는 138·73px, 갓 폭은 107·56px, 받침 폭은 82·44px로 측정했다. 전후 화면은 `build/office-blockout/Release/integrated-route/office-lamp-shape-and-scale.png`에 저장했다. 새 비율의 사용자 직접 플레이 검토는 미확인이다.
- Release·Debug 빌드와 숨김 OpenGL 통합 검사 각각 275개 통과. 조명 집기·내려놓기, 상판 교체, 확대 상자 운반과 탈출을 확인했다.
- 수정 파일은 `rooms/office/OfficeAmes.inc`, `rooms/office/OfficePuzzles.inc`, `rooms/office/README.md`, `docs/office-room-design.md`와 이 기록이다. 공용 코드와 상대 담당 방에 영향 없음. 커밋·푸시·main 통합 미수행.

## 2026-11-27 창문 관찰 후 E 실물화

- 김새누 담당 `saenu` 로컬 구현 및 검증 완료. 트레이를 오르는 동안의 실제 크기 변경을 제거했다. 두 상자가 각각의 상판에 있고 창문에서 보이며 확대 공간이 확보되면 A 상자를 커진 모습으로 그린다. 창문이 완전히 열린 뒤 `E 상자 실물화`를 누르면 그 크기를 실제 상자와 충돌에 적용한다. 다음 E는 창문을 닫는다.
- 실제 렌더에서 미리보기와 실물화 직후 상자 영역의 픽셀이 같은 것을 확인했다. 창문 미리보기와 회수 전 상자 캡처는 `build/office-blockout/Release/integrated-route/office-archive-preview-and-materialized.png`다. 사용자 직접 플레이 검토는 미확인이다.
- Release·Debug 빌드와 숨김 OpenGL 통합 검사 각각 273개 통과. 마지막 단·창문 관찰 중 원래 치수 유지, 연타와 대기, E 확인, 확대 상자 운반과 내 방 전환을 확인했다. Debug의 첫 빌드는 PDB 잠금으로 실패했고 재시도에서 통과했다.
- 수정 파일은 `rooms/office/OfficePuzzles.inc`, `rooms/office/OfficeRoom.h`, `rooms/office/tests/OfficePuzzleTests.cpp`, `rooms/office/README.md`, `docs/office-room-design.md`, `illusion-escape-game-plan.md`와 이 기록이다. 기존 E 콜백을 쓰며 공용 코드와 상대 담당 방에 영향 없음. 커밋·푸시·main 통합 미수행.

## 2026-11-27 창문과 실물화 연출 조정

- 김새누 담당 `saenu` 로컬 구현 및 검증 완료. 시점이 먼저 움직이고 덧창이 뒤따르도록 두 움직임의 속도를 조정했다. 열기는 0.50초, 닫기는 0.42초다. 확대 미리보기는 덧창에 가려진 동안 미리 그려 두므로 상자가 처음 보일 때 이미 정해진 겉보기 크기다.
- E 실물화 때 창턱의 기존 표시등이 0.32초 동안 은은하게 밝아졌다가 돌아온다. 상자 위치와 화면 크기가 이어지는 동안 실제 크기와 충돌을 확정한다. 전환 프레임 비교는 `build/office-blockout/Release/integrated-route/office-window-materialization-timing.png`다.
- Release·Debug 빌드와 숨김 OpenGL 통합 검사 각각 279개 통과. 카메라의 중간 자세와 고정 시점, 덧창이 열리는 중과 실물화 직후의 상자 영역 픽셀 일치, 표시등 원상 복귀와 상자 운반·탈출을 확인했다. 사용자 직접 플레이 검토는 미확인이다.
- 수정 파일은 `rooms/office/OfficePuzzles.inc`, `rooms/office/OfficeRoom.h`, `rooms/office/tests/OfficePuzzleTests.cpp`, `rooms/office/tests/OfficeBlockoutTests.cpp`, `rooms/office/README.md`, `docs/office-room-design.md`와 이 기록이다. 공용 코드와 상대 담당 방에 영향 없음. 커밋·푸시·main 통합 미수행.

## 2026-11-27 사선 관찰과 원근 실물화

- 김새누 담당 `saenu` 로컬 구현 및 검증 완료. 창문을 열면 화각을 유지한 채 최대 0.34m 옆의 시점을 거쳐 약 0.5초 안에 정면으로 이동한다. 정면에서 분류대 앞선과 벽 기준선이 맞고, 열림 완료 후 약 0.22초 뒤 실물화 안내가 나타난다.
- 창문 렌더에서 A 상판과 물건을 관찰점의 투영선을 따라 옮긴다. A와 B의 상자 모델 크기는 같으며 관찰점 기준 깊이는 각각 약 3.13m와 8.45m다. 스탠드 장면에도 같은 카메라 이동과 원근 배치를 적용했다. 양쪽 상판의 실제 위치와 충돌은 유지하고, E를 누르면 상자의 실제 크기와 충돌을 확정한다. 바라보는 동안 확대 윤곽은 이어진다.
- Release·Debug 빌드와 숨김 OpenGL 통합 검사 각각 281개 통과. 사선 자세와 정면 고정, E 대기와 실물화, 상자 영역의 프레임 일치, 운반·탈출을 확인했다. 실제 게임 렌더 비교는 `build/office-blockout/Release/integrated-route/office-ames-parallax.png`다. 사용자 직접 플레이에서의 착시 체감은 미확인이다.
- 수정 파일은 `rooms/office/OfficeRoom.h`, `rooms/office/OfficeAmes.inc`, `rooms/office/OfficePuzzles.inc`, `rooms/office/tests/OfficePuzzleTests.cpp`, `rooms/office/README.md`, `docs/office-room-design.md`, `illusion-escape-game-plan.md`와 이 기록이다. 공용 코드와 상대 담당 방에 영향 없음. 커밋·푸시·main 통합 미수행.

## 2026-11-27 열린 사선 구도와 분류대 정렬

- 김새누 담당 `saenu` 로컬 구현 및 검증 완료. 사선 이동이 덧창에 가려져 효과가 미미하다는 검토를 반영했다. 첫 스탠드 관찰과 실물화 조건이 맞은 경우에 사선으로 덧창을 열고 잠시 유지한 뒤 정면으로 옮긴다. 배치를 확인하거나 실물화한 뒤 다시 열면 정면으로 곧장 전환한다.
- 사선 위치는 옆으로 0.53~0.70m, 위로 0.20m 옮겼다. 두 물체를 동시에 볼 수 있도록 창 폭을 2.18m에서 2.52m로 넓히고, 상판에 같은 띠를 붙였다. 1280×800 상자 장면에서 사선에는 띠의 평균 높이 차이가 약 38px였고 정면에서는 1px 이내였다. 두 상자 앞면의 가로 간격은 약 104px 넓어졌다. 실제 렌더 비교는 `build/office-blockout/Release/integrated-route/office-ames-visible-realignment.png`다.
- Release·Debug 빌드와 숨김 OpenGL 통합 검사 각각 285개 통과. 덧창 개방 뒤 사선 시점 유지, 중간 이동과 정면 고정, 조기 E 입력, 윤곽 유지, 상자 운반과 탈출을 확인했다. 사용자 직접 플레이에서의 착시 체감은 미확인이다.
- 수정 파일은 `rooms/office/OfficeRoom.h`, `rooms/office/OfficeAmes.inc`, `rooms/office/OfficePuzzles.inc`, `rooms/office/tests/OfficePuzzleTests.cpp`, `rooms/office/README.md`, `docs/office-room-design.md`, `illusion-escape-game-plan.md`와 이 기록이다. 공용 코드와 상대 담당 방에 영향 없음. 커밋·푸시·main 통합 미수행.

## 2026-11-27 실내 사선에서 창문 밖으로 이동

- 김새누 담당 `saenu` 로컬 구현 및 검증 완료. 사선 구도가 짧다는 검토와 실내에서 창문으로 이동해 달라는 요청을 반영했다. 짧은 페이드로 보관실 안에 들어가 두 물건 중심이 카메라에서 같은 깊이에 있는 사선 구도를 만든다. 약 0.68초 보여 준 뒤 1.14초 동안 열린 창을 통과해 바깥 정면에 도착한다.
- 관찰 중 상자·스탠드 모델과 화각을 유지한다. 실내에서 보이는 A 상판에는 바닥까지 닿는 관찰용 받침장을 그렸다. 플레이어 몸과 실제 장애물은 원래 위치에 있다. 정면에 멈춘 뒤 E를 눌러야 실제 크기와 충돌이 확정된다.
- Release·Debug 빌드와 숨김 OpenGL 통합 검사 각각 288개 통과. 사선 유지, 카메라가 창문 틈을 통과하는 좌표와 렌더, 조기 입력, 실물화 전후 윤곽 유지, 상자 운반과 탈출을 확인했다. 실제 렌더 비교는 `build/office-blockout/Release/integrated-route/office-ames-pullback.png`다. 사용자 직접 플레이에서의 카메라 체감은 미확인이다.
- 수정 파일은 `rooms/office/OfficeRoom.h`, `rooms/office/OfficePuzzles.inc`, `rooms/office/tests/OfficePuzzleTests.cpp`, `rooms/office/README.md`, `docs/office-room-design.md`, `illusion-escape-game-plan.md`와 이 기록이다. 공용 코드와 상대 담당 방에 영향 없음. 커밋·푸시·main 통합 미수행.

## 2026-11-27 두 물체를 따라가는 관찰 구도

- 김새누 담당. 착시가 눈에 더 잘 들어오게 해 달라는 의견을 반영해 실내 사선을 페이드 뒤 1.02초 유지하고 1.83초 동안 창문으로 이동하도록 조정했다. 이동 중 두 물체를 향하는 시선의 중간을 따라가며 관찰 화각을 일정하게 유지한다. 창턱은 24cm 낮추고 정면 카메라를 상판 쪽으로 기울였다. 트레이 높이 조건과 E 실물화 규칙은 유지했다.
- 두 서류 상자에 같은 크라프트색 몸통과 측면 라벨을 적용했다. 사선에서 정면까지 같은 상자를 추적할 수 있도록 서류장과 색을 구분했다.
- Release·Debug 팀 빌드와 숨김 OpenGL 통합 검사 각각 291개 통과. 1280×800 캡처에서 두 상자 몸통 높이는 사선 35·45px, 정면 82·31px였다. 0.1초 간격으로 이동 중 두 상자의 좌우 여백을 검사했다. E 전후 윤곽, 실물화, 운반·탈출도 통과했다. 실제 렌더 미리보기는 `build/office-blockout/Release/integrated-route/office-ames-reveal.gif`에 저장했다. 사용자 직접 플레이 체감은 미확인이다.
- 수정 파일은 `rooms/office/OfficeRoom.h`, `rooms/office/OfficeAmes.inc`, `rooms/office/OfficePuzzles.inc`, `rooms/office/tests/OfficePuzzleTests.cpp`, `rooms/office/README.md`, `docs/office-room-design.md`와 이 기록이다. 공통 인터페이스 변경 없음. 로컬 검증 완료, 커밋·푸시·통합 미수행.

## 2026-11-27 사선에서 같은 크기로 시작하는 원근 전환

- 김새누 담당. 사선에서 물건이 같은 크기로 보이고 카메라가 창문으로 이동할 때 점차 커지게 해 달라는 요청을 반영했다. 이전 버전은 처음부터 상자 크기가 달랐고 중간에 왼쪽 상자가 최종 크기보다 크게 보였다.
- 각 물건과 분류대에 하나의 투영을 적용하고 상판의 놓임점을 화면 기준점으로 사용했다. 첫 구도에서 두 물건의 국소 원근을 일치시키고, 이동률에 따라 창문 정면의 배율까지 보간한다. 관찰 중 실제 크기와 충돌은 유지하고 E로 실물화한다.
- Release·Debug 팀 빌드와 숨김 OpenGL 통합 검사 각각 292개 통과. 1280×800 렌더에서 사선의 양쪽 상자 몸통은 각각 72×38px, 스탠드 갓은 각각 58×26px였다. 최종 상자 몸통은 왼쪽 142×82px, 오른쪽 52×31px였다. 이동 중 가로·세로 변화, 프레임 안 여백, E 전후 윤곽과 운반·탈출을 검사했다. 실제 게임 렌더 미리보기는 `build/office-blockout/Release/integrated-route/office-ames-gradual.gif`다. 사용자의 직접 플레이 평가는 미확인이다.
- 수정 파일은 `rooms/office/OfficePuzzles.inc`, `rooms/office/tests/OfficePuzzleTests.cpp`, `docs/office-room-design.md`와 이 기록이다. 회사방 내부 변경으로 인계할 공통 변경 없음. 로컬 검증 완료, 커밋·푸시·통합 미수행.
