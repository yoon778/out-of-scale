# BUILD-F5-001 · F5로 최신 도로 퍼즐 실행

## 작업 시작

- 2026-12-02 · 새누 / Codex · `saenu` · 시작 커밋 `deb6206`
- 목표는 기본 솔루션에서 도로 퍼즐 소스를 고친 뒤 F5 한 번으로 최신 Debug x64 게임을 실행하는 것이다.
- 공식 기획서의 차량·룸미러 구간과 기존 실행 파일 미갱신 기록 `B-032`, 중간 파일 위치 결정 `DOC-20261109-08`을 확인했다.

## 변경과 영향

- `project_code/Out_of_Scale/Out_of_Scale.vcxproj`에서 Debug x64 중간 파일 위치를 `%USERPROFILE%\.out-of-scale\build\<프로젝트 경로 해시>\x64\Debug\`로 지정했다. 작업 사본마다 별도 캐시를 사용한다. Visual Studio가 F5 전 증분 빌드에서 변경 여부를 검사하도록 설정했다.
- 이 PC의 Visual Studio 사용자 설정 `%LOCALAPPDATA%\Microsoft\VisualStudio\18.0_134a262a\settings.json`에 변경 시 자동 빌드를 명시했다. 빌드 실패 시 실행 중지 설정도 확인했다. 이 사용자 설정은 다른 로컬 솔루션에도 적용된다.
- 팀원이 이 프로젝트 설정을 받으면 첫 Debug x64 빌드에서 중간 파일을 새로 만든다. 실행 위치는 `project_code/Out_of_Scale/x64/Debug/Out_of_Scale.exe`다.

## 2026-12-02 검증과 인계

- 기존 캐시로 Visual Studio의 F5와 솔루션 빌드를 각각 실행했다. 빌드 실패는 0건이었지만 12월 2일자 `main.obj`가 12월 1일자 EXE에 연결되지 않았다. EXE에는 옛 문구 `룸미러 조절`이 들어 있었다.
- 캐시 위치 변경 후 같은 솔루션에서 F5로 새 EXE를 빌드하고 디버거가 해당 경로의 게임을 실행한 것을 확인했다.
- 도로 퍼즐 파일 `OfficeAlleyMesh.inc`의 수정 시각만 갱신한 뒤 F5로 재검증했다. 19:58:29에 `main.obj`와 EXE가 갱신됐고 게임이 실행됐다. EXE에 새 문구 `골목 실물화`가 있고 옛 문구 `룸미러 조절`과 `좌우 권양기`가 사라진 것을 확인했다. 파일 내용의 Git 차이는 없다.
- 추가 변경 없이 F5를 한 번 더 실행했다. 같은 EXE의 수정 시각을 유지하고 게임을 실행했다. 도로 구간의 화면·조작과 사용자 플레이 검토는 미확인이다.
- 커밋 전 공유 기록 `origin/main:docs/tasks/OFFICE-CITY-PUZZLES-001.md`와 `origin/yoon778:docs/tasks/B-056.md`를 확인했다. 프로젝트 설정과 이 기록을 한 로컬 커밋에 포함한다. 원격 푸시와 main 통합은 미수행이다.
