# OFFICE-CEILING-LAMP-001 — 시설관리실 천장 스탠드

## 작업 시작

- 2026-11-30 / 김새누 작업 지원 / saenu / 기준 커밋 5690901.
- 사용자가 승인했던 회사 계단실의 조명 출구에 천장 스탠드를 사용한다. 공식 기획서 회사 구간, OFFICE-MOON-EXIT-001과 공유 브랜치의 최근 기록을 확인했다.
- 시설관리실에서 스탠드를 떼어 들고 문을 드러낸 뒤 정상 보행으로 차량에 도달하는 것을 완료 기준으로 삼았다.

## 진행·인계

- 시설관리실 천장에 작업 스탠드와 거치대를 배치했다. 방 안에서 조명에 시선을 맞추고 E를 누르면 조명만 분리되어 손에 들린다. 손에 든 조명은 시선을 따르며 가까운 면을 밝힌다. 출구는 3m 안에서 약 1.5초 비추면 드러난다.
- 회사 계단실의 달 집기와 굴림을 제거했다. 출구 열기, 차량 통행과 F9 초기화는 새 소지 상태에 연결했다.
- 회사 수정 파일은 OfficeCorridor.h, OfficeCorridorDraw.inc, OfficeNight.inc, OfficeRoom.h, OfficeOverlook.h, OfficeStairBuilding.h, OfficeStairSpace.h다. OfficeCorridorInteraction.inc, OfficeLitExit.inc, OfficePortableLight.h가 OfficeCorridorMoon.inc, OfficeMoonlitExit.inc, OfficeMoonLight.h를 대체했다. OfficeMoonPhysics.inc를 제거했다.
- OfficeBlockoutTests.cpp와 SchoolTransitionTests.cpp를 새 진행에 맞춰 수정했다. 공식 기획서, 회사 README, 회사 상세 기획, 기존 출구 문서의 링크를 갱신했다.
- 공용 조작은 E를 사용한다. 팀원 인계 시 천장 스탠드 위치와 F9 초기화 규칙을 전달할 수 있다. 로컬 커밋, 푸시, main 통합은 미수행이다.

## 검증 결과

- Release x64 빌드 성공. 회사 통합 검사 1,663개와 학교 전환 검사 55개 통과.
- 시설관리실 밖과 조준이 빗나간 경우에는 집기가 작동하지 않고, 정확히 조준한 E 입력으로 조명이 분리된다. 계단에서 E를 눌러도 스탠드를 계속 들고 있다. 거리·조준·노출 조건, 문 열기, 차량 탑승, 차량 퍼즐을 거쳐 내 방으로 이동하기, F9 초기화를 자동 입력으로 확인했다.
- OpenGL 캡처에서 천장 장착, 분리 뒤 빈 거치대, 손에 든 스탠드, 비춰서 드러난 문을 확인했다. 사용자 직접 플레이는 미확인이다.

## 2026-11-30 — 달 굴리기 복원

- 사용자가 달 굴리기도 유지해 달라고 요청했다. 시설관리실 창에서 달을 E로 집고 계단에서 굴리거나 다시 집을 수 있도록 복원했다. 달의 벽·난간 충돌과 가려진 코너의 반복 귀환도 다시 적용했다.
- 달과 스탠드는 한 번에 하나만 든다. 스탠드를 먼저 집었으면 빈 거치대에 E로 걸고 달을 집을 수 있다. 달이 굴러가는 동안 스탠드를 들 수 있다. 문 노출은 스탠드 소지와 조준으로 작동한다.
- 수정 범위는 rooms/office의 OfficeCorridor.h, OfficeCorridorDraw.inc, OfficeCorridorInteraction.inc, OfficeCorridorMoon.inc, OfficeMoonPhysics.inc, OfficeNight.inc, OfficeRoom.h, tests/OfficeBlockoutTests.cpp다. 회사 README와 회사 관련 기획을 갱신했다.
- 회사 통합 검사는 귀환, 다시 집기, 스탠드 반납과 재사용, 달과 출구 조건의 독립성, 새 조작을 통한 내 방 전환과 F9 초기화를 확인한다.
- 최종 Release x64 빌드 성공. 회사 통합 검사 1,673개 통과, 실패 0개. 사용자 직접 플레이는 미확인이다.

## 2026-11-30 — 기존 작업 보존 커밋
- 사용자 지시로 현재 파일 전체를 보존한다. 겹친 다른 기능도 유지한다.
- 공유 확인: origin/main TEAM 및 origin/yoon778 B-052.
- 이번 검증: Git 변경 범위 확인. 당시 검증은 위 기록을 참고하며 새 실행 검증은 STRUCTURE-001에서 진행한다.
- 로컬 커밋: 이 기록과 함께 저장. 원격 푸시와 main 통합 미수행.
