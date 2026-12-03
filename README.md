# Out of Scale

## 작업과 실행

1. 이 저장소의 `project_code/Out_of_Scale/Out_of_Scale.slnx`를 Visual Studio에서 연다.
2. 시작 프로젝트 `Out_of_Scale`, 구성 **Debug**, 플랫폼 **x64**를 확인한다.
3. **F5**로 현재 소스를 빌드하고 실행한다. 빌드 실패 시 이전 실행 파일을 실행하지 않는다.
4. 명령 인수를 비우고 실행하면 일반 모드로 시작한다. 게임 창에서 **F8**로 일반 모드와 원격 모드를 전환한다. 일반 모드는 마우스 이동, 원격 모드는 왼쪽 버튼 드래그로 시점을 조작한다. 처음부터 원격 모드로 시작하려면 디버깅 명령 인수에 `--remote`를 입력한다.

코드 편집은 `project_code/Out_of_Scale` 안에서만 한다. 학교·회사·군대·내 방은 그 아래 `rooms`에서 작업한다. 같은 이름의 다른 폴더나 과거 실행 파일을 작업 기준으로 사용하지 않는다.

## 폴더

| 위치 | 역할 |
| --- | --- |
| `project_code/Out_of_Scale/main.cpp` | 통합 게임 진입점 |
| `project_code/Out_of_Scale/src` | 공통 입력·오디오·메뉴 |
| `project_code/Out_of_Scale/rooms` | 모든 방과 방별 리소스·검사 코드 |
| `project_code/Out_of_Scale/tests` | 통합 검사 코드 |
| `project_code/Out_of_Scale/assets` | 타이틀 리소스 |
| `assets` | 공용 음악·효과음 원본 |
| `docs` | 설계·협업 규칙·작업 기록 |
| `서류들` | 과제 자료 |
| `build` | 과거 검사 결과 보관. 현재 실행 기준 아님 |
| `tools` | 기존 보조 스크립트 보관. 게임 실행은 Visual Studio 사용 |

Visual Studio 출력은 `project_code/Out_of_Scale/x64/Debug`에 생성한다. 직접 exe를 선택하는 대신 F5를 사용한다. 방별 미리보기 솔루션과 옛 검사 스크립트는 보존하지만 평소 통합 게임 실행 기준은 위 솔루션 하나다.

## 작업 보존

검증과 작업 기록을 포함해 기능별 한국어 커밋을 자동으로 만든다. 커밋·푸시·main 통합 상태는 구분한다. 과거 기록의 `rooms/...`는 현재 `project_code/Out_of_Scale/rooms/...`에 해당한다.

[통합 기록](docs/tasks/STRUCTURE-001.md) · [협업 규칙](AGENTS.md)
