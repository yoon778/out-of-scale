# OFFICE-CCTV-CITY-002 — 계단 렌더링과 CCTV, 도시 진입 개선

## 작업 시작

- 2026-12-01 / 김새누 회사 작업 지원 / `saenu` / 기준 `8b408d2`.
- 공식 기획서 회사 구간, OFFICE-DARK-STAIRS-001, OFFICE-GUARD-CCTV-001, OFFICE-029, 최신 공유 TEAM과 B-055를 확인했다.

## 진행·인계

- 계단실에서는 화면 밖 계단 구간과 시설관리실을 통째로 그리기 전에 걸러낸다. 발코니 개구부가 카메라에 들어올 때만 바깥 장면을 그린다. 달의 구면 정점, 삼각형 인덱스, 크레이터 명암을 재사용하고 가시 범위 안일 때 정점을 한 번씩 변환한다.
- CCTV는 모니터 벽을 바라볼 때만 갱신한다. 정적인 화면은 저장하고 굴러가는 달이 지나가는 채널 중심으로 갱신한다. 내부는 낮은 기본 조명에 달이 닿는 디딤판과 난간이 밝아진다. CCTV에 별도 해상도의 깊이 텍스처를 사용한다.
- 외부 행에는 건물과 배경 구조를 걷어낸 계단 모형을 보여 준다. 같은 계단과 분리된 계단참 메시를 정면과 측면에서 촬영하며, 모니터 크기에 맞춰 전체 구조가 들어오게 프레이밍한다.
- 차량 탑승 0.65초에 기존 도시 접근 지점으로 이동한다. 약 2초간 감속하여 기존 룸미러 퍼즐 시작 위치에 정차한다. 이후 도시 퍼즐 경로를 유지한다.
- 코드와 검사는 `project_code/Out_of_Scale/rooms/office/`의 OfficeCarEscape.h, OfficeCorridor.h, OfficeCorridorDraw.inc, OfficeCorridorMoon.inc, OfficeGuardStation.h, OfficePenroseShowcase.h, OfficeTrafficPuzzle.h, tests/OfficeBlockoutTests.cpp, tests/OfficeTrafficTests.cpp에 한정했다. README와 상세·공식 기획을 갱신했다.
- Visual Studio Debug x64에서 임시 시작점으로 실행했다. 게임 화면에서 어두운 내부 CCTV의 움직이는 달과 국소 조명, 펜로즈 정면·측면, 12채널을 확인했다. 같은 실행에서 탑승 0.65초에 도시로 전환하고 약 2초 뒤 기존 지점에 정차하는 C++ 검사를 통과했다.
- 확인 뒤 CCTV 달빛 밝기·범위와 펜로즈 디딤판·수직면의 명암 차이를 높였다. 임시 시작점과 카메라 설정을 소스에서 제거했다. Esc로 Windows UI 제어가 중지되어 최종 변경을 재빌드하지 못했다.
- 전후 프레임 시간, 최종 화면, 전체 도시 퍼즐의 플레이 및 별도 C++ 통합 검사는 미확인이다. 로컬 커밋, 원격 푸시, main 통합은 미수행이다.

## 2026-12-01 — 펜로즈 CCTV 인지성 개선

- 삼각 계단의 정면과 측면 비교 시안을 먼저 생성했다. 시안의 넓은 디딤판, 짙은 수직면, 황색 계단참 표시, 짙은 배경을 CCTV 전용 3D 모형에 반영했다. 세 변마다 16개 단이 있으며 정면의 동일한 시선 위에 다른 깊이의 연결부를 둔다. 카메라를 이동하면 같은 모형에서 틈이 드러난다.
- 변경 파일: `project_code/Out_of_Scale/rooms/office/`의 OfficePenroseShowcase.h, OfficeGuardStation.h, tests/OfficeBlockoutTests.cpp와 `docs/office-room-design.md`. 정면·측면 투영 검사가 새 모형의 연결부를 참조하도록 갱신했다.
- 정적 차이와 공백을 점검했다. 원본 작업 환경은 `SAENU`였다. VMware에 테스트 VM이 표시되지만 vmrun의 게스트 접근에는 암호가 필요했고, 현재 세션에서 게스트 호스트 이름과 정확한 변경분 전달을 확인하지 못했다. 게임 빌드·실행·화면 확인은 보류했다.
- 로컬 커밋·원격 푸시·main 통합은 미수행이다. 실제 화면의 사용자 검토는 미확인이다.

## 2026-12-01 — 경비실 창 차단과 CCTV 재배치

- 요청 이미지의 경비실 창을 바닥부터 천장까지 막아 밖의 계단을 가렸다. 경비실 안에서는 해당 외부 계단을 그리지 않는다.
- CCTV 12대를 세 벽에 2×2로 배치했다. 기존 벽 상단에는 앞서 만든 CCTV용 펜로즈 모형의 정렬·착시 해제 화면을 나란히 두고, 오른쪽 벽에는 달이 지나는 내부 계단, 막은 창 쪽 벽에는 탈출 동선을 배치했다. 각 화면 너비는 1.98m에서 2.68m로 약 35% 커졌다. 펜로즈 벽을 바라보는 셔터 조건을 유지했다.
- 정적인 카메라 화면을 재사용하고 시야에 있는 벽의 카메라만 갱신한다. 책상과 충돌 영역을 함께 옮겼다. 경비실 창 차단 깊이 검사와 모니터 벽별 촬영 경로를 기존 통합 검사에 추가했다.
- 변경 파일: `project_code/Out_of_Scale/rooms/office/`의 OfficeGuardStation.h, OfficeOverlook.h, OfficeCorridorDraw.inc, OfficeCorridorInteraction.inc, tests/OfficeBlockoutTests.cpp와 `docs/office-room-design.md`.
- `git diff --check`를 통과했다. VMware에서 테스트 VM이 실행 중이지만 게스트 접근에 암호가 필요했다. Windows 호스트 이름과 변경분 반영을 확인하지 못해 Visual Studio 빌드, 통합 검사 실행, 화면 확인 및 사용자 검토는 보류했다.
- 회사 구간 경비실에만 적용했다. 로컬 커밋·원격 푸시·main 통합은 미수행이다.

## 2026-12-03 — 남은 경비실·계단실 변경 검증과 공유

- 김새누 / Codex. 기존 미커밋 작업도 커밋·푸시하고 main에 병합해 달라는 요청에 따라 0cd88dd 위에서 경비실 창 차단, 세 벽의 CCTV 12대, 펜로즈 비교 화면, 계단실과 달 렌더링 최적화를 함께 정리했다. 이전 기록의 차량 전환 시점은 이후 도로 개편으로 대체됐다. 이번 커밋은 차량 동선을 변경하지 않는다.
- 이번 파일은 docs/office-room-design.md, illusion-escape-game-plan.md, 이 기록과 project_code/Out_of_Scale/rooms/office/ 아래 OfficeCorridor.h, OfficeCorridorDraw.inc, OfficeCorridorInteraction.inc, OfficeCorridorMoon.inc, OfficeGuardStation.h, OfficeOverlook.h, OfficePenroseShowcase.h, tests/OfficeBlockoutTests.cpp다. 파이썬 캐시는 제외했다.
- saenu의 Visual Studio Debug x64 게임 빌드와 git diff --check 통과. 이번 공유 작업에서 별도 C++ 통합 검사와 실제 화면·조작은 재확인하지 않았다. 사용자 플레이 검토 미확인. saenu 커밋 및 원격 공유 후 main 통합 대상으로 지정했다.

### 2026-12-03 · main 병합 검증

- origin/saenu에 decd00d 푸시 완료. origin/main b17649e에 충돌 없이 병합했다. 회사 코드가 saenu와 일치하며 미해결 충돌과 공백 오류가 없다.
- 병합본 Visual Studio Debug x64 게임 빌드 성공. 임시 작업 폴더의 증분 빌드 경고 MSB8029가 있었다. 실행과 화면 검토는 이번 검증 범위에 포함하지 않았다. 이 기록을 병합 커밋에 포함해 main에 공유한다.
