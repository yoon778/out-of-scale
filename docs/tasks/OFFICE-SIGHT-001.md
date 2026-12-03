# OFFICE-SIGHT-001 계단실의 초기 가시거리

## 작업 시작
- 2026-12-03 김새누·Codex, saenu 7ab1740. 회사 기획서와 OFFICE-CCTV-CITY-002 기준. 사용자 요청대로 초기 가시거리만 소폭 넓힌다.

## 진행·인계
- 2026-12-03 인계 가능. 거리 배율을 0.65에서 0.71로 변경해 약 5.25m부터 시작한다. 화각·밝기·세 바퀴 상한 유지.
- 수정 파일은 docs/office-room-design.md, project_code/Out_of_Scale/rooms/office/ 아래 OfficeCorridor.h, README.md, tests/OfficeBlockoutTests.cpp 및 docs/tasks/OFFICE-SIGHT-001.md.
- 사용자 직접 검증 요청 이전 Visual Studio Debug x64 별도 계단 검사 660개 통과. 수동 체감은 사용자 확인 예정. 이후 재실행 없음.
- origin/main 및 origin/yoon778 B-061 확인. 상대 영향 없음. 이 기록과 로컬 커밋, 푸시·통합 미수행.
