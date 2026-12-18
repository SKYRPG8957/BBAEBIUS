# A · #49 파손된 무기의 손 피벗과 낙하

`GearStress`, `WeaponRemnant`, `WeaponFracture`를 적용한 뒤 사용한다. 결투·장비 ID, 대미지와 유효 거리, 보조 무장 지급은 전투 시스템 담당이다.

## 최소 연결

- `Performer.inl`에 `#include "WeaponBreakView.inl"`을 `ShieldBody.inl` 아래에 추가하고 `FPerformer`에 `FWeaponBreakView WeaponView;`를 둔다.
- `Armory.inl::Equip`에서 `Sword->SetRelativeLocation(...)` 직후, M을 비우기 전에 아래를 호출한다. 주 장비와 강화 장식이 모두 포함된 정점 및 실제 사용 중인 원본 UV를 확보한다. 왕의 빈 메시에는 호출하지 않는다.

```cpp
WeaponView.Capture(M, Sword, Kit, Sand::BladeMount::mace(Equipment, Style));
```

- 승인된 방패 접촉의 `Result.weaponBroke`가 처음 참이 된 시점에 공격자에게 아래를 전달한다. 월드 단위 속도는 m/s, 법선은 월드 단위벡터다. 둘을 생략하면 최근 평가된 손 피벗과 날끝 궤적으로 방향을 계산한다. `Result.local`은 방패 로컬 좌표라서 월드 속도 자리에 쓰면 안 된다.

```cpp
Attacker.WeaponView.Contact(F.gear.bout, F.gear.weaponId, Serial, Result,
                           Hit.bladeVelocity, Hit.touch.normal);
```

- `FPerformer::Weapons` 시작부, 특히 사망 처리의 이른 반환 전에 `WeaponView.Step(F.gear, F, Fallen);`을 호출한다. 오른손 상실이 별도 판정이라면 세 번째 인자에 해당 조건을 더한다. 현재의 `F.severed`는 왼팔 상태다.
- 기존 사망 시 `Release(Sword,...);` 한 줄만 `if (!WeaponView.OwnsRelease()) Release(Sword,...);`로 감싼다. 방패와 투망, 기존 온전한 무기 낙하는 유지한다. 타이틀·상점·결과 화면 등에서 배우를 정리하고 새로 시작할 때 `Man.WeaponView.Reset();`을 호출한다. 일시정지 중에는 유지한다.
- 기존 장비를 쓰는 동안 `weaponId`와 `weaponBroken`을 유지하고 파손 직후 공격자의 이전 날끝 영역을 비운다. 다음 피격부터 `WeaponRemnant::trim`과 `profile(...).loss()`를 반영한다. 부러진 무기의 추가 구조 파손은 거절하되, 짧은 무기의 공격 자체는 검증된 타점에 따라 처리한다.

## 표현과 물리

장착 시 원본 메시와 `FProcMeshSection`의 정점만 복사해 작업 스레드에서 손 부분과 분리될 부분의 섹션·충돌점을 준비한다. 작업은 배우나 컴포넌트 포인터를 캡처하지 않는다. 결과는 그 장착 복사본에서만 조회할 수 있다. 교체·재시작 후 과거 타격은 다시 재생하지 않는다.

기존 무기 컴포넌트는 `hand_r`와 C09a의 기준이다. 원본 0번 렌더 섹션을 끄고 자식 컴포넌트로 남은 짧은 무기를 표시한다. 중심을 뺀 정점과 같은 상대 이동량을 보상한다. 원본 정점의 색, UV, 접선과 재질을 복사하고 절단선의 교차점은 원본 변을 따라 UV를 보간한다. 새로운 단면에만 별도 투영을 쓴다.

날끝·부러진 장대·철퇴 머리는 실제 파손 포즈, 맞부딪힌 면의 반력과 접선 속도, 그 시점 손의 운동을 따른다. 한 조각은 여러 볼록 형상이 있어도 하나의 물리 몸체다. 임의의 새 타격과 방패 밀림을 막기 위해 원래 무기 낙하와 동일하게 월드 정적 지형만 충돌한다. 모든 지지점에서 초기에 바닥 여유 0.42cm를 확보하고 이후에는 물리 엔진이 움직인다. 짧은 무기 역시 사망·오른손 상실 때 한 번만 놓는다. 자루를 든 채 장비를 새로 장착하면 이전 조각과 원본 표시를 정리한다.

## 확인

```powershell
zig c++ -std=c++17 -Wall -Wextra -Werror -O2 -UNDEBUG Tests/weapon_break_view.cpp -o weapon_break_view.exe
.\weapon_break_view.exe
```

`ShieldBreakView.inl`과 `WeaponBreakView.inl`을 함께 불러오는 독립 검사다. 실제 장비 정점과 별도 C++ 스레드를 사용한다. 엔진 컴포넌트와 물리는 대역이다. 다섯 무기의 손잡이·UV·재질 유지, 판정과 표시 사이의 이동, 왼팔만 잃는 상황, 파손과 사망 동시 발생, 화면 전환과 지연 작업, 양손 장비 동시 손실을 검사한다.

UE 컴파일과 실기 영상은 미검증이다. 한 프레임에 양쪽 장비가 파손되는 경우 Chaos 쿠킹과 렌더 업로드 비용, 교량·모래에서의 관통과 굴림, 삼지창 갈퀴 사이, 손목 회전, 다음 결투에서의 잔상 여부를 확인한다. 준비 작업 완료 전에 바로 부러지면 원본이 잠시 남을 수 있다. 렌더 지연 중에도 게임 판정은 즉시 짧은 길이를 적용해야 한다.
