# OFFICE-003 — 회사 다섯 퍼즐 연결

## 작업 시작

- 날짜 / 담당: 2026-11-23 / 김새누 작업 지원 Codex.
- 상태: 구현·자동 검증 완료, 사람 플레이 검토 대기. 브랜치 `saenu`, 시작 `33388d3`. 기존 회사 블록아웃·기획·이미지의 미커밋 변경을 보존한다.
- 요청: 승인된 회사 기획의 퍼즐을 구현한다.
- 확인: 현재 AGENTS·TEAM·협업 규칙, 공식 회사 절·상세 기획, OFFICE-001·002, 공용 PerspectiveCarry·Player·BoxRenderer, 학교 정렬과 군대 그림자 구현을 확인한다. fetch 후 공유 main/saenu `33388d3`, yoon778 `f9611e4`로 기존 공유 기록에 추가 변경 없음.
- 범위: 회사 내부 상호작용·상태·실제 충돌·렌더링, 회사 업데이트와 완료 시 기존 내 방 진입 연결, 검증과 문서. 군대·내 방·공용 API·빌드 설정 변경 없음.
- 완료 기준: 실제 E 집기·놓기·장치 조작과 유지 시점 정렬로 5개 퍼즐을 연속 해결한다. 닫힌 B–C 문·임시 다리 제거·닫힌 출구가 진행에 따라 변하고, 한 손 휴대·회수·재시도·낙하 복구·재방문이 유지된다.

## 구현 순서

1. 공용 원근 계산으로 회사 물건의 단일 휴대·지지면 배치·동적 충돌을 구성한다.
2. 원본의 시점 복사와 받침·문·안쪽 레버를 연결한다.
3. 선풍기·블라인드·종이 고정·프로젝터 조준·시점 정렬로 작업등을 실물화한다.
4. 실제 광원과 가림판의 그림자 윤곽을 표시·지지·복사 입력에 공유하고 같은 출력물을 확대해 다리로 사용한다.
5. 광원을 운반·장착하고 같은 판을 축소·차폐에 재사용하여 출구를 만든다.
6. 공개 조작 경로의 해결·오답·복구와 실제 렌더링, 통합 전환을 검증한다.

## 진행·인계

- 마지막 갱신일: 2026-11-23. 다섯 퍼즐을 연속 해결할 수 있는 기본 형상 시제품을 구현했다.
- 실제 변경 내용:
  - 회사 물건 다섯 개의 단일 휴대·원근 배치·지지면/가림/충돌 검사를 구현했다. 유효하지 않은 놓기는 휴대를 유지하고, 자신의 유일한 발판은 회수하지 못한다.
  - P1 파일함의 세 단을 실제 충돌로 구성하고 상부 시점에서 원본을 복사한다. 사본 감압으로 B–C를 열고 안쪽 레버로 고정해 사본을 C에 가져간다. 중복 복사는 막고 B 복사기로 회수한다.
  - P2 선풍기 크기·거리·방향에 따른 바람, 블라인드 상승, 종이 여백 고정과 그림 가림, 상대 마우스 프로젝터 조준을 조합했다. 서로 다른 두 면의 투영이 시점에 맞아 0.75초 유지되면 작업등을 만든다.
  - P3 점광원과 가림판의 그림자 다각형 하나를 표시·발판·출력 입력에 공유했다. 작업등을 들면 즉시 그림자 지지가 사라진다.
  - P4 현재 그림자에서 테이퍼 판을 출력해 동일한 물체를 확대한다. 실제 판의 윤곽이 양 둑을 지지해야 다리가 된다. 양쪽 둑 재설치와 출력기 반납·재출력을 제공한다.
  - P5 같은 작업등을 E 헤드에 장착하고 다리였던 판을 축소해 거치대에 세운다. 실제 광선과 판 다각형의 교차로 방해 획만 지우고, 벽/칸막이에 나뉜 문 윤곽을 0.85초 정렬 유지하면 실제 출구 충돌을 제거한다.
  - 회사 업데이트·출구 통과를 기존 팀 루프에 연결했다. HomeRoom의 기존 시작점으로 자동 진입한다. F3 재방문은 위치·물건·영구 결과를 유지하며 완료 후 반복 전환하지 않는다.
  - 공유 점프 수치로 3.2m 틈을 우회할 수 있어 틈 위 높이 2.05m의 가시 설비 덕트를 추가했다. 일반 천장 4.8m와 공용 이동·점프는 그대로다. 주황 임시 다리는 제거했다.
  - 검증 중 발견한 판과 고정 둑의 중첩 회수 오류, 장착 광원의 자기 차폐, 좁은 투영 면의 가장자리 가림을 수정했다. 자기 차폐 제외는 실제 발광 모듈에만 적용하고 차폐판의 다각형 교차는 유지한다.
- 실제 수정 파일:
  - `rooms/office/OfficeRoom.h`
  - `rooms/office/OfficePuzzles.inc` (신규)
  - `rooms/office/OfficeGeometry.h` (신규)
  - `rooms/office/tests/OfficePuzzleTests.cpp` (신규)
  - `rooms/office/tests/OfficeBlockoutTests.cpp`
  - `rooms/office/tests/run-blockout.ps1`
  - `rooms/office/README.md`
  - `rooms/office/captures/puzzles/01-file.png`, `02-copy.png`, `03-projector.png`, `03b-materialized-lamp.png`, `04-shadow.png`, `05-printed-bridge.png`, `06-negative-space.png`, `07-formed-exit.png` (실제 렌더 캡처)
  - `project_code/Out_of_Scale/main.cpp`
  - `illusion-escape-game-plan.md`, `docs/office-room-design.md`, `docs/tasks/OFFICE-003.md`
- 실행한 검증과 결과:
  - `./rooms/office/tests/run-blockout.ps1 -Configuration Release`: 팀 Release x64 빌드 성공, **189 checks, 0 failures**.
  - `./rooms/office/tests/run-blockout.ps1 -Configuration Debug`: 팀 Debug x64 빌드 성공, **189 checks, 0 failures**.
  - `./project_code/Out_of_Scale/tests/run-school-transition.ps1`: **21 checks, 0 failures**. 기존 학교 완료·군대 진입·재방문 회귀 검사.
  - 기본 회사 검사는 공개 메서드만으로 처음부터 판 출력·축소·출구 실물화를 수행한다. 비공개 정답 플래그 직접 수정이나 `private public` 매크로는 최종 테스트에 없다. 초기 디버깅용 읽기 진단 매크로는 제거했다.
  - 정답 경로는 이동/점프/E/시점/업데이트로 연결한다. 오답·경계 검사 일부는 별도 관찰 위치를 입력한다. 실제 루프 테스트의 최종 출구 접근은 공개 Player 위치 API로 출구 앞에 둔 뒤 실제 W 입력으로 통과한다. 처음부터 끝까지 실제 마우스를 사용한 사람 플레이를 주장하지 않는다.
  - 추가 검증: 사본 중복 방지, 지지 없는 배치 거부, 문 레버 후 사본 회수, 문진 회수 시 종이 해제, 잘못된 조준과 작은 차폐판·오답 관찰 위치 거부, 실제 그림자 건너기·같은 윤곽 출력, 판 위에서 회수 금지·둑에서 회수 가능, E쪽 다리 재설치 후 왕복, 바람 제거 후 작업등·출구 유지.
  - 공간/통합 검증: 닫힌 B–C, 아트리움·외벽·천장 충돌, 네 점프 출발 위치의 최대 이동 속도 우회 방지, 틈 낙하·유지보수 벽·사다리 복구, 실제 루프 일시정지/F3 위치·장착 상태 보존, 회사 출구에서 Home 자동 전환과 완료 회사 재방문.
  - 숨김 OpenGL 창에서 실제 공간 및 퍼즐 프레임을 렌더링했고 GL 오류 없이 저장했다. 화면에서 작업등 실물화·그림자 통로·빈칸 문과 열린 문을 확인했다. 캡처는 합성 장면이 아닌 실행 렌더이며 PPM의 픽셀을 PNG로 변환했다.
  - 빌드·검사 원본 로그: `build/office-blockout/Release/`, `build/office-blockout/Debug/`, `build/school-transition-tests/`. 퍼즐 전용 실행도 `-Puzzles`로 제공한다.
  - `git diff --check` 통과. 문서 경로·상대 링크·UTF-8 인코딩 확인.
- 남은 문제 / 다음 작업: 사람이 F3에서 무해설 첫 플레이를 하며 정렬 시점·물체 회수·도구 재사용의 발견성과 소요 시간을 확인하고 단서를 조정한다. 최종 미술·사운드·GPU별 성능은 별도 작업이다. 군대 완료 후 회사 자동 진입은 이번 범위에 넣지 않았다.
- 공통 약속 변경: 없음. 기존 원근 계산과 렌더러 API를 사용했다. `main.cpp`는 회사 분기만 추가·연결했으며 군대·내 방 내부 구현, 공용 Player/BoxRenderer/PerspectiveCarry, 빌드 프로젝트 파일은 수정하지 않았다.
- 커밋 전 확인한 상대 기록: 이번 요청에 커밋이 없어 해당 단계는 미수행. 작업 시작 때 fetch한 공유 `main/saenu=33388d3`, `yoon778=f9611e4` 및 관련 작업 기록을 확인했다.
- 미검증: 사람의 첫 플레이·발견 난이도·재미, GPU별 성능. 저장 파일 시스템은 기존에 없으므로 디스크 저장을 새로 추가하지 않는다. 런타임 방 재방문의 상태는 보존한다.
- 상대 담당 영향: 기존 HomeRoom 시작 위치와 함수 계약을 사용해 회사 완료만 연결한다. 상대 방의 퍼즐·입력·공용 원근 API는 수정하지 않는다.
- 로컬 커밋 / 원격 푸시 / main 통합: 미수행.

## AI 활용

- 사용자가 전체 회사 기획·규모 확장에 이어 퍼즐 구현을 요청했다. 별도 재승인을 요구하지 않고 승인된 순서로 구현한다. 구현 결과의 사람 검토는 아직 미확인이다.


## 날짜별 진행

- 2026-11-23: 승인된 다섯 퍼즐을 회사 소유 코드에 연결했다. 공개 조작 해결 경로와 실제 통합 루프의 자동 검사를 통과하고 조작법·기획 상태를 갱신했다. 작업 브랜치는 `saenu`이며 `main`에서 작업하지 않았다. 기존 OFFICE-001/002와 이미지·미커밋 변경을 보존했고 커밋·푸시·병합은 수행하지 않았다.


## 2026-11-23 후속 — Visual Studio 실행 오류

- 요청/현상: 사용자가 Visual Studio 실행 오류를 보고했다. 기대 결과는 기본 Debug x64에서 빌드 후 게임 실행, 실제 결과는 C1083으로 GL/glm/glm.hpp 및 GL/glew.h를 찾지 못해 빌드 실패였다.
- 재현: 현재 saenu/33388d3 및 미커밋 회사 변경 상태에서 Visual Studio 18 Insiders MSBuild로 `/p:Configuration=Debug /p:Platform=x64`만 지정해 두 번 재현했다. 원래 VS 로그도 같은 오류였다. 재현 단계에서 코드는 변경하지 않았다.
- 원인: 기존 테스트와 play-release는 OpenGLRoot와 PreferredToolArchitecture를 명령행으로 전달한다. 사용자의 VS 기본 구성에는 해당 경로와 호스트 컴파일러 설정이 없었다. OpenGL 경로를 추가한 첫 빌드에서 대형 MilitaryGeometry.inc의 C1060(컴파일러 힙 부족)을 추가로 확인했다.
- 수정: `project_code/Out_of_Scale/Directory.Build.props`에 설치되어 있는 `$(USERPROFILE)/source/libs/OpenGL`을 빈 OpenGLRoot의 기본값으로 지정하고 PreferredToolArchitecture=x64를 설정했다. Out_of_Scale 프로젝트에만 적용한다. 기존 명령행 OpenGLRoot는 덮어쓰지 않는다.
- 로컬 범위: `.git/info/exclude`에 위 props의 정확한 경로를 추가해 PC 전용 설정으로 남겼다. 공유 vcxproj·공용 코드·팀원 빌드 설정은 변경하지 않았다. 다른 PC에는 자동 전달되지 않는다.
- 검증: 별도 OpenGLRoot나 컴파일러 아키텍처 인자 없이 Insiders MSBuild Debug x64 빌드 성공. Visual Studio 프로젝트 언로드·다시 로드 후 실제 F5 실행으로 학교 화면 표시를 확인했다. 앞선 CLI 기반 빌드 검사와 실제 IDE 실행 확인을 구분한다.
- 증거: `build/office-vs-launch/vs-original.log`, `default-repro.log`, `default-repro-2.log`, `debug-fixed.log`(C1060), `debug-x64-fixed.log`(성공).
- 남은 확인: VS 기본 Release의 LTCG 경로는 이번 Debug 오류 수정으로 검증하지 않았다. Release 플레이는 기존 play-release.cmd 경로가 유지된다.
- AI/사람 검토: 사용자가 실행 방법을 Visual Studio로 확인했다. 에이전트가 빌드 로그·실행 화면을 확인했으며 수정 후 사용자 직접 재실행 결과는 미확인이다.
- 브랜치 saenu 유지. 커밋·푸시·병합 없음.

## 2026-11-23 후속 — 복사실 서류 트레이

- 사용자 피드백: 기존 파일함이 사무용품보다 작은 계단처럼 보였다.
- 변경 내용: 갈색 상자 외형을 높이가 다른 서류 트레이 세 칸으로 교체했다. 열린 받침 구조, 색인 탭이 달린 서류 묶음, 얇은 종이 단면과 옆면 라벨을 넣었다. 시작 소품 크기를 절반으로 줄이고 기존 분류 책상 위에 올렸다. 확대 후 같은 세 단의 충돌을 사용한다.
- 적용 파일: `rooms/office/OfficeRoom.h`, `rooms/office/OfficePuzzles.inc`, `rooms/office/tests/OfficePuzzleTests.cpp`, `rooms/office/README.md`, `docs/office-room-design.md`, `illusion-escape-game-plan.md`, 이 작업 기록.
- 확인: 숨김 OpenGL에서 [책상 위 트레이](../../rooms/office/captures/puzzles/00-file-organizer.png)와 [확대해 놓은 트레이](../../rooms/office/captures/puzzles/01-file.png)를 캡처하고 두 화면을 확인했다. 공개 조작 검사에서 책상 위 집기, 원근 확대, 세 단 점프, 창 너머 복사, 회사 출구까지 이어지는 경로가 Debug와 Release에서 각각 190개 통과했다.
- 범위와 공유: 기존 BoxRenderer의 이동 메시를 사용한다. 회사 외 파일의 코드·빌드 설정 영향 없음. saenu 로컬 작업이며 커밋·푸시·병합은 미수행. 변경 외형에 대한 사용자 검토는 미확인.

## 2026-11-23 후속 — 흰 원본 큐브 복사

- 사용자 피드백은 흰 큐브 상호작용이 잘 안 된다는 것이었다. 기존 복사는 원본의 작은 충돌 상자에 정확히 조준하는 동시에 같은 시선으로 사본 전체를 하나의 받침에 올려야 했다.
- 반영: 창으로 원본이 보이는 범위에서 큐브 주변의 작은 조준 오차를 허용했다. 관찰 위치에서 계산한 원근 크기를 사용하고, 가까운 투영점은 사본 전체가 받침에 닿도록 보정한다. 벽과 물체의 가림, 받침 지지, 사본 한 개 조건을 적용한다.
- 피드백: 관찰창 위에 `E COPY` 표지를 추가하고 복사 가능한 원본과 사본 위치를 초록 테두리로 표시한다. [복사 직전 실행 화면](../../rooms/office/captures/puzzles/02a-copy-ready.png).
- 변경 경로: `rooms/office/OfficeRoom.h`, `rooms/office/OfficePuzzles.inc`, `rooms/office/tests/OfficePuzzleTests.cpp`, `rooms/office/README.md`, `docs/office-room-design.md`, 이 기록, `rooms/office/captures/puzzles/02a-copy-ready.png`와 `02-copy.png`.
- 확인: Debug·Release 각각 193개 검사, 실패 0. 지상에서 E를 눌러도 복사되지 않음, 큰 조준 오차 거부, 다른 높은 관찰 위치 수용, 큐브 옆 근접 조준에서 미리보기와 E 복사, 문 열림과 사본 회수, 회사 출구까지 검증했다. 숨김 OpenGL에서 표지와 미리보기를 확인했다. 사용자의 직접 재플레이는 미확인이다.
- 공유: saenu 로컬 작업이다. 회사 내부 구현만 수정했으며 공용 측 계약 변경과 커밋·푸시·병합은 없다.

## 2026-11-23 후속 — 생활관 방식의 트레이 확대

- 요청은 서류 트레이 확대를 기존 방처럼 바꾸는 것이었다. 군대 생활관의 `MilitaryRoom.cpp`와 공유 `PerspectiveCarry.h` 및 생활관 배치·낙하 기록 B-001, B-004~006을 확인했다.
- 구현: 공용 집기 원근 비율을 사용해 트레이가 조준선에서 커지다가 벽·가구 직전에 멈춘 위치에 실제 모델을 표시한다. E로 같은 위치에 놓으면 중력으로 떨어지면서 커진다. 착지 후 크기를 유지하며 확대 중 주변 충돌이 생기면 크기를 제한한다. 조준선에 공간이 없으면 발 근처에서 놓을 수 있는 위치를 찾는다.
- 변경: `rooms/office/OfficePuzzles.inc`, `rooms/office/tests/OfficePuzzleTests.cpp`, `rooms/office/README.md`, `docs/office-room-design.md`, 이 기록과 캡처 두 장. 트레이의 기존 3단 메시와 발판 충돌을 사용하며 생활관의 정리 슬롯과 회사 다른 소품의 배치 로직은 이번 범위 밖이다.
- 검증: Debug·Release 각각 199개 검사, 실패 0. 조준 시 벽 간격, 미리보기와 실제 놓는 순간의 위치·크기, 높게 놓은 트레이의 낙하 확대·착지·정지와 트레이를 밟아 첫 복사를 하고 회사에서 탈출하는 경로를 검사했다. [트레이를 들고 조준한 화면](../../rooms/office/captures/puzzles/01a-file-held.png)과 [착지 후 화면](../../rooms/office/captures/puzzles/01-file.png)을 실제 숨김 OpenGL에서 캡처했다. 사용자 직접 재검토는 미확인이다.
- 공유: `saenu` 로컬 변경이며 공용 API 및 다른 담당 코드 수정, 커밋·푸시·병합은 없다.

## 2026-11-23 후속 — 선풍기·출력판 확대와 휴대 화면

- 요청: 선풍기와 출력판에도 트레이의 생활관 방식 확대를 적용하고 실제 배치 크기 미리보기는 생략한다.
- 구현: 세 소품이 회사 내부의 공통 원근 배치·낙하·확대 계산을 사용한다. 들고 있을 때는 작은 소품만 화면 한쪽에 보인다. 선풍기는 놓을 때의 수평 조준 방향을 유지한다. 출력판은 틈 위에서 낙하·확대하고 양 둑을 지지하는 실제 다각형이 착지하면 바닥 높이에 맞춰 고정된다. 회수한 판은 거치대에서 차폐판으로 쓸 수 있다.
- 파일: `rooms/office/OfficePuzzles.inc`, `rooms/office/tests/OfficePuzzleTests.cpp`, `rooms/office/README.md`, `docs/office-room-design.md`, 이 기록과 캡처 4장.
- 검증: Debug·Release 각각 206개 검사, 실패 0. 공중에 놓은 선풍기의 크기 증가와 방향 유지, 블라인드 상승, 출력판의 낙하·확대·안착, 건너기와 양쪽 재설치, 판의 차폐 재사용과 출구 통과를 확인했다. 실제 렌더의 [휴대 중 선풍기](../../rooms/office/captures/puzzles/03a-fan-carried.png), [놓은 직후 출력판](../../rooms/office/captures/puzzles/04a-plate-released.png), [안착한 다리](../../rooms/office/captures/puzzles/05-printed-bridge.png)를 저장했다.
- 인계: 사용자 직접 플레이 검토는 미확인이다. `saenu` 로컬 변경이다. 공용 원근 API와 다른 방의 코드는 기존 계약을 사용한다. 커밋·푸시·병합은 하지 않았다.

## 2026-11-23 후속 — 초록 배치 윤곽선 제거

- 요청: 첨부된 작업등 휴대 화면처럼 배치 예상 위치에 보이는 초록색 박스를 제거한다.
- 반영: 회사 물건의 배치 박스와 흰 원본·사본 위치의 윤곽선 렌더를 제거했다. 흰 큐브는 복사 가능할 때 기존 모델의 표면만 민트색으로 표시한다. 회사 퍼즐 조작과 배치·복사 판정은 기존 계산을 사용한다.
- 파일: `rooms/office/OfficePuzzles.inc`, `rooms/office/tests/OfficePuzzleTests.cpp`, `rooms/office/README.md`, `docs/office-room-design.md`, 이 기록과 캡처 두 장.
- 검증: Debug·Release 각각 206개 검사 통과. [작업등을 든 다리 화면](../../rooms/office/captures/puzzles/05-printed-bridge.png)에서 배치 박스가 사라졌고, [복사 가능 상태](../../rooms/office/captures/puzzles/02b-copy-tint.png)에서 큐브의 표면색을 확인했다. 사용자의 수정 후 실행은 미확인이다.
- 공유: `saenu` 로컬 변경. 상대 담당과 공용 API 영향 없음. 커밋·푸시·병합 미수행.

## 2026-11-23 후속 — 조준 위치의 원근 휴대 모델

- 사용자가 회사 소품, 학교 공책과 열쇠를 들 때 화면 크기가 유지되는 슈퍼리미널식 표현을 요청했다. 학교 지원 코드와 함께 [SCHOOL-015](SCHOOL-015.md)에 기록했다.
- 회사는 소품 다섯 개를 카메라에 고정된 작은 모델 대신 조준 깊이에 맞춘 실제 모델로 그린다. 원근 비율을 유지하며 벽에 닿기 전까지 보여 준다. 초록 배치 윤곽선은 사용하지 않는다.
- 회사 Debug·Release 각각 207개 검사 통과. 실제 렌더 캡처와 공개 조작으로 가까운·먼 조준과 트레이·선풍기·출력판·문진·작업등을 사용하는 연속 탈출 경로를 확인했다. 사람의 직접 조작은 미확인이다.
