# SUBMISSION-001 제출본 테스트룸 제외

## 작업 시작

- 2026-12-05 / 김새누 / saenu / ea13af8
- 공식 기획서 10절, GEOMETRY-001, B-063 확인. 사용자가 요청한 제출 ZIP에서만 개발용 방과 연결 코드를 제외한다.

## 진행·인계

- 2026-12-05 완료. 기존 ZIP 교체가 거부되어 바탕화면에 Out_of_Scale-Source-Final.zip 별도 생성.
- 제출본 project_code/Out_of_Scale 기준 rooms/test/TestRoom.cpp와 TestRoom.h 제외. main.cpp에서 테스트룸 시작 인자·맵·장면·창 제목·이동·HUD 분기 제거. Out_of_Scale.vcxproj 및 Out_of_Scale.vcxproj.filters에서 해당 파일 등록 제거.
- AI가 원본 일치와 ZIP 115개 항목의 무결성, 프로젝트·필터 XML과 로컬 include 경로, 전용 참조 제거를 확인했다. 사용자 요청에 따라 빌드·실행 생략. 사람 검토 미확인.
- 원본 소스와 상대 담당 작업에 영향 없음. 제출 시 Final ZIP 사용. 저장소 변경은 docs/tasks/SUBMISSION-001.md만 로컬 커밋. 푸시·통합 없음.
