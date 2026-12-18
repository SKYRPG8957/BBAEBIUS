# A · #49 방패 파손과 화면 전환

CP03의 `ShieldBody.inl`, `GearStress.h`, `ShieldFracture.h`와 C09a 타격 결과를 사용한다. 이 단위는 화면 표현과 떨어진 장비만 소유한다. 대응하는 방어 해제와 무장 전환은 판정 직후 전투 코드에서 적용한다.

## 통합 앵커

1. `Performer.inl`의 `#include "ShieldBody.inl"` 바로 뒤에 `#include "ShieldBreakView.inl"`을 넣는다. `FPerformer`의 `FShieldBody GroundShield;` 바로 뒤에 `FShieldBreakView ShieldView;`를 추가한다.
2. `Armory.inl`의 `Equip`에서 아군 색과 손잡이 위치가 결정된 `Shield->SetRelativeLocation(RoundGrip?...);` 다음에 아래 호출을 넣는다. 이 시점의 M은 원본 방패다. 궁정용 빈 메시와 투망은 제외한다.

```cpp
if (Sand::usesShield(Kit)) ShieldView.Capture(M, Shield, Kit);
```

3. `FPerformer::Weapons`의 기존 `GroundShield.Drop` 바로 **전에** 아래를 호출한다. 이 한 곳을 통하면 주인공과 상대, 팀 전원이 동일한 순서로 처리된다. 기존 낙하·사망 분기를 유지한다.

```cpp
ShieldView.Step(GroundShield, F, Drop, F.gear);
```

4. 실제 공격이 승인된 게임 스레드에서 피격자에게 다음 호출을 한 번 전달한다. 장비 ID와 라운드 번호를 먼저 동기화한다. 파손 후에도 해당 방패 ID는 다음 장착까지 유지한다. `Serial`은 피격 방패 기준으로 1부터 증가한다. 판정과 같은 번호를 쓴다. `ClearanceM`은 확보된 안쪽 여유를 미터로 전달한다. 모르면 0으로 두면 패임 이동은 제한되고 표면 도색과 파손은 작동한다.

```cpp
if (Result.accepted && Result.local.shield) {
    Man.ShieldView.Contact(Victim.gear.bout, Victim.gear.shieldId, Serial, Result, ClearanceM);
}
```

5. `ArenaMode.cpp`의 `CollectShield`에서 기존 `Free.Add(Man.GroundShield, Man.Shield);` 뒤에 `Man.ShieldView.Collect(Free);`를 넣는다. 기존 D04의 발 접촉 보조 목록은 한 프레임에 최대 10개다. 초과 조각도 자체 Chaos 충돌을 유지한다.
6. 타이틀·인트로·상점·결과 화면에 진입하거나 결투 재시작, 지속되는 배우의 장비 교체, 종료 전에는 주인공, 단일 상대와 남은 팀 배우에게 `Man.ShieldView.Reset(Man.GroundShield);`를 호출한다. 일시정지는 기존 상태를 유지한다. `Reset()`도 표시와 충돌을 즉시 정리하고 다음 `Step`에서 원본 소유 플래그를 지운다. 화면 진입 시 한 번 호출한다. 새 라운드와 장비 ID 변경도 `Step`에서 검사한다.

## 소유권과 시간 순서

- 원본 손잡이와 원본 섹션을 유지한다. 외형 갱신에는 방패 자식 컴포넌트 한 개를 쓴다. 손상된 표면을 공개할 때 원본 0번 섹션만 숨긴다. 원본 컴포넌트가 C09a의 접촉 기준과 D04의 실제 몸체 역할을 유지한다.
- 작업 스레드는 원본 정점 복사본, 누적 손상 값, 최신 충격 값만 읽는다. 로컬 변형, 삼각형 분할, UV, 정점 색상, 재질 키, 접선과 충돌점 준비를 수행한다. 공유 작업의 완료 신호를 확인한 게임 스레드만 결과를 읽고 컴포넌트와 Chaos를 조작한다. 늦은 이전 도색은 폐기한다. 파손은 대기 중인 도색을 취소한다. 이전 작업을 기다리며 프레임을 막지 않는다.
- 파손 순간에 원래 방패 한 개를 D04로 풀어 준다. 팔 절단이나 사망과 같은 프레임이라도 `GroundShield.Released`를 공유한다. 게임 스레드에서 한 번의 `Step`에 숨겨진 파편을 하나씩 준비한다. 모두 준비되면 현재 원본의 회전, 각 중심에서의 속도와 회전 속도를 읽고 원본 렌더와 충돌을 먼저 끈 뒤 2~3조각을 함께 공개한다. 실패하면 통방패 한 개의 낙하를 유지한다.
- 표면적 비율로 질량을 나눈다. 파편 중심으로 메시와 실제 지지점을 함께 옮기고 월드 자세를 보정한다. 분리 변위와 속도는 질량 중심 이동 합이 0이 되도록 조절한다. 각 파편은 개별 D04 볼록 충돌, 바닥 여유, 연속 충돌 감지를 쓴다. 지면에서 낮은 속도로 0.36초 머무른 물체만 수면 상태로 바꾼다. 발에 닿으면 다시 움직일 수 있다.
- 새 리그가 이미 파손된 상태만 전달받으면 원본을 숨긴다. 이전 타격을 새로 생성하지 않는다. 현재 장비와 일치하는 실제 사건이 도착하면 그때 한 번 처리한다.

## 검증과 남은 확인

```powershell
zig c++ -std=c++17 -Wall -Wextra -Werror -O2 -UNDEBUG Tests/shield_break_view.cpp -o shield_break_view.exe
.\shield_break_view.exe
```

독립 검사는 실제 `ShieldBreakView.inl`과 3종 방패 정점, 별도 C++ 작업 스레드를 사용한다. 엔진 컴포넌트와 물리 인터페이스는 테스트 대역이다. 늦은 결과, 같은 프레임의 절단·사망, 원본 1개에서 파편 2~3개로 전환, 월드 위치와 질량·속도 합, 정지 후 재접촉, 결투 교체와 종료를 검사한다. 관련 `shield_fracture`, `gear_stress`, `gear_contact`, `noon_d04`, `shield_hull`, `shield_sight` 회귀도 통과했다.

UE 빌드와 실제 플레이는 미검증이다. 통합 후 모래와 높은 교량에서 원형·장방패의 정면과 뒷면, 파편이 나타나는 프레임, 원본 중복, 바닥 관통, 재접촉, 상점 진입, 재시작과 팀 표적 전환을 녹화해 확인한다. `FShieldBody::Drop`의 볼록 충돌 쿠킹은 게임 스레드에서 동시에 진행된다. 파손 프레임 시간은 Unreal Insights로 별도 측정한다. 기존 통방패의 절단·낙하는 `-ArenaShieldTest`로 다시 확인한다.
