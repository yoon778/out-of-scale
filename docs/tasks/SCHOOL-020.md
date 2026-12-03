# SCHOOL-020 공책 힌트 간소화

## 작업 시작
- 2026-12-03 김새누·Codex / saenu / 83f9b08. 공식 기획서 학교와 SCHOOL-017 기준. 사용자가 공책 힌트를 쉽게 줄여 달라고 요청했다.

## 진행·인계
- 2026-12-03 구현 완료. 거울과 확대 화면 모두 왼쪽에는 칠판 목표 숫자와 E, 오른쪽에는 프로젝터로 바닥 종이를 비추는 방법만 남겼다. 목표값은 기존 배열을 사용하며 조작과 판정은 유지했다.
- 변경 파일은 project_code/Out_of_Scale/rooms/school/SchoolRoom.cpp, project_code/Out_of_Scale/rooms/school/README.md, illusion-escape-game-plan.md, docs/tasks/SCHOOL-020.md.
- 이전 문구 참조 제거와 두 표시 경로 확인, git diff --check 통과. 사용자 직접 검증 요청에 따라 빌드·실행·화면 확인은 미수행. 실제 글자 크기와 가독성은 사용자 확인 예정.
- origin/main 및 origin/yoon778의 bd196a4와 B-060 확인. 상대 담당 엔딩 작업과 학교 변경 범위가 분리된다. 이 기록과 로컬 커밋, 원격 푸시·병합 미수행.
