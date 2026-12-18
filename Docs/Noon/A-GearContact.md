# A · 접촉 시점의 무기와 방패

[기준 C09a](https://github.com/SKYRPG8957/BBAEBIUS/commit/7a2ed74694fb0c2339e55dc74c69f6c06dcebe5cb3061ff688c2904de51b5120)와 [GearStress](A-GearStress.md)를 먼저 적용한다. 저장소의 C09a 자세 기록과 날의 회전 호를 재사용한다. 이 변경은 측정값만 넘긴다.

## 실제 입력과 호출 순서

- FFallingWeapon::Strike가 C08a 장착 확인을 통과하면 실제 무기와 방패 컴포넌트에서 원점과 단위 축을 읽는다. 손목 위치와 검 손잡이 위치가 다르다. 무기 종류는 Cast.Kit과 BladeMount::mace에서 얻는다. 실기 외의 시험은 MeasuredStrike::Pose의 grip, shield, weapon, guardKit을 직접 채운다. 두 좌표계의 원점은 월드 m다. x, y, z는 각 장비의 로컬 축을 월드로 회전한 단위 벡터다.
- 접촉 시점은 C09a가 공격 유효 구간을 잘라 검사한 뒤 원래 표본 사이 비율로 환산해 둔 Hit.touch.time이다. 손목에서 손잡이와 선택된 날 단면의 끝까지 각각 호를 따라간다. 두 장비의 기저는 공통 회전축으로 최단 회전한다. 칼날의 절삭 방향은 검의 로컬 +Y다. 방패는 로컬 +Z가 바깥이다. 접촉점은 위치로, 법선과 상대속도는 방향으로 변환한다. 상대속도는 이미 m/s라 방패 이동 속도를 다시 빼지 않는다.
- DirectionLive의 04와 UE의 05 연결에서는 양쪽 Weapons를 갱신한 뒤 기존 Blade.sample의 반환 비트를 쓴다. 도중에 무효화된 타격과 회피는 비트가 꺼져 있다. 기존 호출을 다음 형태로 확장하며 같은 표본에서 두 번 호출하지 않는다.

```cpp
const unsigned accepted = Runtime->Blade.sample(Game, Runtime->EdgeA, Runtime->EdgeB,
                                                 Hero, Rival, PoseDt);
auto gear = [&](FFallingWeapon& edge, Sand::Fighter& f, Sand::Fighter& t) {
    const auto input = edge.Live.takeGear(Runtime->Blade.poseTick,
                                         f.gear.weaponId, t.gear.shieldId);
    if (!input.touch.valid()) return;
    const auto result = f.gear.strike(t.gear, input);
    if (!result.accepted) return;
    // 기존 방어 한 건에 파손 전환·국소 표시·소리를 연동한다.
};
if (accepted & 1u) gear(Runtime->EdgeA, Game.a, Game.b);
if (accepted & 2u) gear(Runtime->EdgeB, Game.b, Game.a);
```

- f.gear와 t.gear의 actorId에는 해당 전투원의 DirectionLive::id를 쓴다. 주인공은 1, 적은 2+slot이다. 무기·방패 ID는 호출자가 지급한 논리 장비 번호다. C09a의 컴포넌트 번호는 표본 사이 교체 판정에만 쓴다. 보강 테두리와 목재가 기본이며 전체 금속 방패라면 takeGear의 네 번째 인자에 Sand::GearStress::Material::Metal을 준다.
- takeGear는 같은 자세 번호의 유효한 한 건을 넘긴 뒤 비운다. 누락된 자세, 새 결투, 장비나 몸체 교체, 메뉴 전환과 다른 상대의 표본을 이어 붙이지 않는다. 회전이 2.94 rad를 넘거나 기저가 불확실하면 장비 손상 입력만 버린다. C09a 방어나 패리 결과는 그대로 둔다.

## 검증

```sh
c++ -std=c++17 -O2 -Wall -Wextra -Werror -UNDEBUG Tests/gear_contact.cpp -o Saved/gear_contact
Saved/gear_contact
```

- 독립 C09a 테스트의 상대속도 14 m/s 이동 방패는 30·60·120·144·240 Hz 모두 검 0.560, 방패 0.173, 접촉 1건이었다. 같은 표본에서 중복 소비는 0건이다. Tests/noon_c09.cpp와 BBAEBIUS_GEAR_C09를 켠 Tests/gear_stress.cpp도 통과했다.
- 한 표본 구간에 검이 142도 회전하고 방패가 109도 돌아가는 반례에서 원래 구간의 35% 지점에 닿았다. 계산된 옆 하중은 0.963이었다. 같은 접촉점과 길이를 두고 마지막 프레임의 검 방향만 쓰면 0이 되었다. 두 번째 날 단면과 손잡이의 호, 패리, 잘못된 축, 장비 변경, 이력 초기화도 검사한다.
- 이 단위에서는 UE 5.9를 실행하지 않았다. A·B는 1·3인칭 양쪽에서 검날·손잡이·방패의 실제 접촉 직전과 직후 6프레임, 방패를 거두는 중의 패리, 사망으로 취소된 동시 타격, 4-1 상대 교대를 정상 속도와 0.25배속으로 확인한다. 다른 상대 장비가 깨지거나 기존 방어와 별도 이펙트가 겹치면 반려한다.
