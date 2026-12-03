# GAME-STORY-001 나가도 되나요? 1인칭 독백

## 작업 시작

- 2026-12-03 / 김새누·Codex / saenu / d790bf1
- 공식 기획서 illusion-escape-game-plan.md 1·3·4~7절, GAME-UNITY-001과 SCHOOL-019 확인. 목표는 한 사람의 학교, 군대, 회사, 귀가를 이어 주고 플레이어가 발견한 일에만 반응하는 자막이다.
- 완료 기준은 이동을 막지 않는 한 줄 자막, 중복 방지, 진행 정체 시 선택적 힌트, 뒤돌아본 뒤 모형 인식, 마지막 문 통과 후 대사다.

## 진행·인계

- 2026-12-03 구현 완료, 사용자 실행 확인 대기. 새 세션에서 독백 기록을 초기화한다. 일반 문장은 2.35~4초, 문장 사이 1.1초를 기본으로 한다. 화면 중앙의 E 안내를 유지하며 하단 83%에 글자와 그림자를 그린다. 일시정지와 포커스 상실 시 출력을 멈춘다.
- 학교의 계단·가짜 복도·생활관 진입, 정리와 야간 훈련, 업무와 반복 계단, 도로와 귀가를 진행 상태에 연결했다. 시점이 맞는 문과 다리, 생활관, 계단, 백미러 등에서 55초간 관련 상태가 그대로면 조건에 맞춰 한 번만 혼잣말로 단서를 준다.
- 하차 문구에서 책상이라는 말을 뺐다. 하차가 끝나고 회사 모형 방향을 0.35초 넘게 본 뒤 반응한다. 기억 홀 소품은 실제 선택 판정과 소품 목록의 책갈피 정보를 사용한다.
- 마지막 문 앞에 대사를 몰아넣으면 바로 나간 플레이어가 듣지 못하므로 세 번의 회상을 올라가는 높이에 나누었다. 문을 지나면 다른 대사보다 마지막 인사를 우선한다. 빠르게 이동하거나 시선을 돌리면 놓친 장면의 대사는 생략할 수 있다.
- 확인 범위는 소스 흐름과 변경 내역, 공백 검사다. 사용자 직접 검증 지시에 따라 빌드·실행·화면 및 조작 검사는 미수행. 학교부터 정상 진행, 일시정지, 모형을 보기 전후, 기억 홀 소품, 마지막 문과 새 게임에서 확인 필요.
- 공유 기록 origin/main과 origin/yoon778의 B-061(719c5e9), B-060 확인. 양쪽의 별도 엔딩 및 메뉴 작업과 통합할 때 main.cpp의 그리기 순서와 마지막 자막을 확인할 것. 군대·내 방의 조회 함수 추가, 기존 조작과 퍼즐 판정 유지.
- 이 기록과 함께 로컬 커밋. 원격 푸시·main 통합 미수행.

## 실제 수정 파일

- docs/tasks/GAME-STORY-001.md
- illusion-escape-game-plan.md
- project_code/Out_of_Scale/main.cpp
- project_code/Out_of_Scale/rooms/shared/Monologue.h
- project_code/Out_of_Scale/rooms/school/SchoolRenderer.cpp
- project_code/Out_of_Scale/rooms/school/SchoolRoom.cpp
- project_code/Out_of_Scale/rooms/school/SchoolRoom.h
- project_code/Out_of_Scale/rooms/military/MilitaryRoom.cpp
- project_code/Out_of_Scale/rooms/military/MilitaryRoom.h
- project_code/Out_of_Scale/rooms/office/OfficeRoadPuzzles.h
- project_code/Out_of_Scale/rooms/home/HomeFinale.cpp
- project_code/Out_of_Scale/rooms/home/HomeFinale.h
- project_code/Out_of_Scale/rooms/home/HomeRoom.h

## 날짜별 진행 및 AI 활용

- 2026-12-03 사용자가 스토리에 맞는 1인칭 독백 계획 후 구현 요청. 기존 기획과 실제 진행 상태에 맞춰 대본과 표시 조건 작성. 사용자 플레이 평가는 미확인.
