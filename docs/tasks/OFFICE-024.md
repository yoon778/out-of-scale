# OFFICE-024 — 수납 구역 배치와 그림판 틈 제거

## 작업 시작

- 날짜 / 담당 / 브랜치: 2026-11-29 / 김새누 담당 Codex / saenu, f4d9599 기준.
- 사용자 요구: 보관함이 덩그러니 놓인 배치, 옆에서 보이는 틈, 바닥으로 늘어지는 그림을 수정.
- 확인 자료: TEAM·협업 규칙, 회사 공식 기획, OFFICE-021·022·023, TITLE-001. 완료된 회사–계단 연결과 타이틀 코드를 보존한다.
- 범위: 회사 그림판 렌더·주변 비품·동일 형상의 충돌·검사, 관련 기획·작업 기록. 공용 입력·메뉴·다른 방 변경 없음.
- 완료 기준: 바닥 그림 완전 제거, 닫힌 좌우 틈 차폐, 일상적인 수납 구역 구성, 달 충돌 후 가장자리 발견과 실제 탈출 유지. 정면·근거리·양옆 화면과 회귀 검사 확인.
- 상태: 인계 가능 — 구현·자동 조작·화면 검증 완료. 수정본 사용자 확인 대기.

## 진행·인계

- 보관함 그림 전체를 수직 판에만 배치하고 바닥 투영과 바닥 접지 그림을 제거했다.
- 사선 벽을 그림으로 위장하던 배경 대신 실제 평평한 벽에 판을 맞췄다. 판 양옆 벽과 통로 측벽을 이어 닫힌 측면 틈을 막았다.
- 닫힌 상태는 같은 면을 연속해서 그려 이음선 반짝임을 막는다. 달 충돌 뒤 바깥으로 5도 나와 실제 탭이 드러나고, 당기면 88도 열린다. 벽 안으로 여는 기존 방식에서는 막힌 측벽이 탭을 가리므로 개방 방향을 바꿨다.
- 주변에 실제 철제 보관함, 상자가 쌓인 낮은 수납장과 관리 표지를 배치했다. 비품의 동일 경계로 플레이어·달 충돌과 가림을 처리한다.
- 실제 수정 파일:
  - rooms/office/OfficeStorage.h (신규 실제 비품과 공용 충돌 경계)
  - rooms/office/OfficePaintedPanel.inc
  - rooms/office/OfficeCorridor.h
  - rooms/office/OfficeMoonPhysics.inc
  - rooms/office/tests/OfficeBlockoutTests.cpp
  - rooms/office/README.md
  - docs/office-painted-panel-design.md
  - docs/office-room-design.md
  - illusion-escape-game-plan.md (회사 설명 한 문단만 갱신, 타이틀 관련 변경 보존)
  - docs/tasks/OFFICE-022.md, docs/tasks/OFFICE-024.md
  - docs/images/office-storage-front-near.png
  - docs/images/office-storage-sealed-and-hit.png
  - docs/images/office-storage-near-before-after.png
  - docs/images/office-storage-open.png
- 실행한 검증과 결과:
  - 수정 문서 UTF-8·상대 링크, 저장한 PNG 4장의 형식·크기 검증 통과. 공식 기획서 `git diff --check` 통과.
  - 검증 로그 보존: `build/panel-storage-release.log`, `build/panel-storage-debug.log`. 공용 `tests.log`는 다른 검증 실행으로 덮어써질 수 있다.
  - `rooms/office/tests/run-blockout.ps1 -Configuration Release`: 팀 실행파일 빌드 성공, **649 checks, 0 failures**.
  - `rooms/office/tests/run-blockout.ps1 -Configuration Debug`: 팀 실행파일 빌드 성공, **649 checks, 0 failures**.
  - 기존 회사–계단 연결의 양방향 보행과 시점·높이 유지, 계단 반복·달 자유 굴림, E로 판 개방, 실제 통로를 통한 Home 도착, F9 초기화 회귀 통과.
  - 30/60/144fps 해제·5도 정착, 약한 비껴 맞힘, 가까운 투입, 일시정지, 탭 가림과 반복 층 공유 유지.
  - 모든 보관함 그림 정점이 수직 판 안에 있고 바닥 조각이 없음을 검사. 닫힌 측벽 우회·탭 접근 차단, 낮은 수납장의 플레이어 충돌과 달의 첫 반발 확인.
  - 판이 앞으로 열리는 경로에 플레이어가 있으면 멈추고, 비우면 이어 열리는 것을 확인. 열기만 해서는 완료되지 않음.
  - 숨김 OpenGL 창의 정면·근거리·닫힌 왼쪽·닫힌 오른쪽·충돌 후 옆면·개방 캡처 확인. 기존 바닥 그림과 늘어난 발, 닫힌 측면의 빈 공간을 제거했다.
  - [정면과 근거리](../images/office-storage-front-near.png), [충돌 전 닫힌 옆면 / 충돌 후](../images/office-storage-sealed-and-hit.png), [가까운 정면 수정 전 / 후](../images/office-storage-near-before-after.png), [개방](../images/office-storage-open.png).
  - 초기 비품 반발 검사는 1초 뒤 최종 속도를 검사해 두 번째 보관함 충돌까지 섞였다. 비품 중심으로 투입하고 첫 반발을 관찰하도록 검사 경로를 수정했다. 달의 움직임이나 반사를 강제하지 않았다.
- 미검증: 수정본의 자연스러움·발견 난이도에 대한 사람 평가. F9로 시작해 달을 얻은 뒤 수납 구역에서 확인할 수 있다. 자동 검사는 사용자 평가를 대체하지 않는다.
- 상대 영향: OFFICE-023의 좌표 변환·연결 통로, TITLE-001의 시작 메뉴를 보존한다. 공유 API 변경 없음.
- 로컬 커밋 / 원격 푸시 / main 통합: 미수행, 요청 없음.

## 날짜별 진행

- 2026-11-29: 사용자 지적 세 가지에 맞춰 공간·측벽·그림 배치를 수정. Release·Debug 각각 649개 검사, 실제 엔진 화면 확인 완료. 문서와 원본 캡처 보존. 커밋·푸시 미수행.

## AI 활용과 사람 검토

- 사용자가 문제를 배치·옆 틈·바닥 늘어짐으로 구체화했다. 그 범위에 맞춰 시각적 구조를 수정했다.
- 최종 수정본 사용자 확인은 미확인. 자동 검사는 자연스러움에 대한 사람의 판단을 대체하지 않는다. 이번 검증은 렌더·자동 입력이며 사용자의 수동 플레이를 수행했다고 기록하지 않는다.

## 2026-11-29 — 바닥 접지 후속 수정

- 사용자 검토: 보관함이 벽에 떠 보이므로 바닥에 놓인 모습으로 수정 요청.
- 담당·기준: 김새누 담당 Codex, `saenu` / `f4d9599`. 공유 브랜치 fetch 후 `origin/main`·`origin/yoon778` `062295b`와 GIT-20261128-01 확인. OFFICE-PROPS-001의 회사 소품과 TITLE-001 입장 연출을 보존한다.
- 목표·범위: 그림판의 하단 투영과 받침대만 수정. 바닥 그림 없이 모든 받침 하단이 실제 바닥선에 닿고 정면·근거리·옆면 및 기존 탈출 동작이 유지되면 완료.
- 원인: 투영된 전체 높이를 정규화하면서 가장 낮은 한 점만 바닥 근처에 놓였고 나머지 발은 위로 떠 있었다.
- 변경: 원근 투영의 바닥 기준을 실제 바닥 높이 0에 고정. 개별 발은 바닥에 닿는 연속된 낮은 받침대로 교체. 기존 수직 판·충돌·개방 로직은 유지.
- 수정 파일: `rooms/office/OfficePaintedPanel.inc`, `rooms/office/tests/OfficeBlockoutTests.cpp` (기존 정점 검사 하한을 실제 바닥 높이로 갱신), `docs/office-painted-panel-design.md`, `docs/images/office-cabinet-grounded.png`, 이 기록.
- 검증: `run-blockout.ps1 -Configuration Release`와 `-Configuration Debug`로 팀 실행파일 빌드 및 각각 **718 checks, 0 failures**. 회사 소품 후속 검사도 포함된 현재 전체 검사 수다. 실제 E 입력·그림판 개방·내 방 도착·F9 회귀 통과. 로그는 `build/panel-grounding/release.log`, `build/panel-grounding/debug.log`.
- 화면: 숨김 OpenGL 렌더의 정면·근거리·왼쪽 옆면 확인. [수정 후 정면·근거리](../images/office-cabinet-grounded.png)에서 받침 하단이 벽과 바닥 경계에 붙고, 바닥 투영이나 닫힌 옆 틈이 생기지 않는 것을 확인했다.
- 문서 UTF-8·상대 링크와 PNG 형식·크기 검증 통과. 공통 API·입력·달 물리 변경 없음.
- 상태: 인계 가능. 수정 후 자연스러움에 대한 사용자 평가는 미확인. 커밋·푸시·main 통합 미수행.

## 2026-11-29 — 정면 입체감 후속 수정

- 사용자 검토: 바닥 접지는 괜찮아졌으나 정면이 납작함. 옆의 실제 보관함처럼 입체감 요청.
- 담당·범위: 김새누 담당 Codex / `saenu`. 그림판의 고정 투영·색·면 경계만 수정. 완료된 OFFICE-PROPS-001과 TITLE-001 보존. 최신 공유 기준 `062295b` 유지 확인. 기존 퍼즐·충돌·개방 변경 없음.
- 원인: 바닥 접지 보정이 윗부분까지 적용되어 원근 형태가 틀어졌으며, 그림과 실제 보관함의 면 명암·외곽선 표현도 달랐다.
- 구현 방향: 바닥 보정은 하단 0.5m에 한정하고 윗부분의 실제 눈높이 투영 복원. 가상 보관함 각도 12도에서 28도로 변경해 옆판을 넓힌다. 실제 BoxRenderer와 같은 면별 밝기·철판 경계선 및 앞문 색을 그림에 고정해서 그린다.
- 완료 기준: 정면·근거리에서 옆판과 문 두께 구분, 바닥 접지 유지, 옆면에서 평판 유지, 기존 탈출 검사 통과.
- 실제 수정 파일: `rooms/office/OfficePaintedPanel.inc`, `docs/office-painted-panel-design.md`, `docs/images/office-cabinet-depth.png`, 이 기록. 검사 코드 추가·공통 API 변경 없음.
- 검증: Release·Debug 팀 실행파일 빌드 성공. 기존 `run-blockout.ps1` 각각 **718 checks, 0 failures**. 모든 그림 정점이 수직 판 내부임을 확인하고 달 충돌·판 개방·내 방 도착·F9 초기화 회귀 통과. 로그 `build/panel-depth/release.log`, `build/panel-depth/debug.log`.
- 화면: 숨김 OpenGL의 [정면·근거리 캡처](../images/office-cabinet-depth.png)에서 넓어진 옆판·문 두께·철판 경계 확인. 옆면 캡처에서 평면 유지, 바닥 접지 유지 확인. 화면 평가의 최종 판단은 사용자 확인 대기.
- 문서 UTF-8·상대 링크·PNG 형식과 크기, 수정 소스 whitespace 검사 통과.
- 상태: 인계 가능. 커밋·푸시·통합 미수행.

- 2026-11-29 후속 사용자 검토: 고정 그림의 정면 위장이 여전히 부족하므로 충돌 전 실제 입체, 충돌 후 평면으로 바뀌는 대안을 적용했다. 현행 규칙·코드·검증은 [OFFICE-025](OFFICE-025.md)를 따른다.
