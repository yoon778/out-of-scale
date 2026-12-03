# SCHOOL-019 계단실 미닫이문 그림 정리

## 작업 시작

- 2026-12-03 / 김새누·Codex / saenu / f7c8981
- 목표와 완료 기준은 학교 복도의 기존 시점 정렬과 E 실물화를 유지하면서 정렬한 순간부터 완성된 일반 문으로 보이게 하는 것.
- 공식 기획서 학교 복도 항목, GAME-UNITY-001 및 학교 안내서 확인.

## 진행·인계

- 2026-12-03 계단실 게시판·당번표·점검표·체크 선을 제거했다. 도구함 안쪽과 맞은편 벽에 같은 나무 문짝, 유리창 한 장과 매립 손잡이를 나눠 투영했다. 문이 될 때 색과 모양을 유지한다. 정렬 판정·시간·충돌·열림 동작은 유지했다.
- 수정 파일
  - project_code/Out_of_Scale/rooms/school/SchoolCorridor.cpp
  - project_code/Out_of_Scale/rooms/school/SchoolCorridor.h
  - project_code/Out_of_Scale/rooms/school/README.md
  - illusion-escape-game-plan.md
  - docs/tasks/SCHOOL-019.md
- 검증은 Visual Studio Debug x64 별도 검사 프로젝트에서 변경 소스를 빌드하고 정렬·실물화·열림 세 장면을 캡처해 확인했다. 사용자 게임을 종료하거나 기본 실행 파일을 교체하지 않았다. 기본 F5 재실행과 사람의 플레이 평가는 미확인.
- 공유 기록 origin/main의 docs/tasks/OFFICE-CCTV-CITY-002.md, origin/yoon778의 docs/tasks/B-060.md 확인. 공통 인터페이스 변경 및 상대 작업과 겹침 없음.
- 이 기록과 같은 로컬 커밋에 포함. 푸시·main 통합 미수행.

## 날짜별 진행 및 AI 활용

- 2026-12-03 사용자가 사진 속 입구를 일반 문으로 바꾸되 착시를 유지하도록 명시했다. 퍼즐과 진행 순서는 그대로 두고 문 그림과 관련 설명만 변경했다.
- 2026-12-03 인계 가능. 학교 1,063개, 전환·화면 저장 87개 검사 모두 통과. git diff --check 통과.
