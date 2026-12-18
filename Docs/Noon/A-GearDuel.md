# CP04 실전 장비 파손

LeadMotion 4~14의 GearStress, WeaponRemnant를 전제로 한다. 비공개 파일과 공용 UE 실행부는 포함하지 않는다.

## 통합

* round에서 실제 학교와 팀원이 결정된 뒤 영웅 1, 나머지는 2+slot으로 gear를 지급한다. actor는 카메라 순서에 무관한 고유값이다. 공격자의 장비 키는 f.gear.weaponId, 방어자의 방패 키는 t.gear.shieldId다. 교체된 물건에만 새 일련번호를 준다. gear.bout과 gear.owner도 대조한다. 부러져도 마지막 조각과 연결할 키는 유지한다. 재장착을 위한 Game::equipGear(f,actor)는 같은 지급을 반복해도 수리하지 않는다. 장비 교체를 처리하는 코드에서는 최종 school, weapon 설정 후 한 번 호출한다.
* 기존 측정된 방어 타격의 G.measuredHit 성공과 방어 소비 이후에만 다음을 실행한다. 공통 측정의 owner와 victim은 위 actor와 일치해야 한다. 파손 순간의 막기, 반격, hp 기록은 그대로 남는다.

```cpp
const auto Result=f.gear.strike(t.gear,Sample);
if(Result.accepted){
    f.applyGearDamage();
    t.applyGearDamage();
}
```

* 다음 틱부터 canBlock, guarding, bodyAllows(Bash), start(Bash), fallGuard와 방패 떨어뜨리기가 파손 상태를 함께 확인한다. 깨진 상태에서 왼팔을 잃으면 팔만 분리한다. 오른팔은 현재 통증과 악력만 다루며 왼팔 손실로 판정하지 않는다. 보호구가 온전해도 경직이나 팔 부상 중에는 기존 규칙이 우선한다.
* 원래의 모션은 f.move, 실제 잔여 타격은 f.contactMove()다. 검날과 굽은 검은 날이 남고 창과 삼지창의 자루는 둔타로 처리한다. 도보, 기마 대 기마, 기마 대 보병 모두 손실 길이를 한 번만 뺀다. 그물, 투석, 방패 치기는 본무기 길이를 빼지 않는다. 실제 UE 스윕은 Armory와 EdgeRig 담당자가 WeaponRemnant::trim과 최초 파손 시 이전 궤적 초기화를 연결한다.

## 검수

`zig c++ -std=c++17 -Wall -Wextra -Werror -O2 -UNDEBUG Tests/noon_a_gear_duel.cpp -o gear.exe` 후 실행한다. 추가로 Tests/fracture_check.cpp에서 30~240Hz 교정 궤적과 integrated=1을 확인한다. UE의 -ArenaFractureCheck는 별도 실기 검수한다. 실제 프레임의 조각 충돌, 낙하, 잔여 메시와 사거리 불일치, 재장착 또는 조준 변경으로 파손이 사라지는 경우 반려한다.
