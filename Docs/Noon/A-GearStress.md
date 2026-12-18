# A · 방패와 검의 접촉 손상 계산

[#49](https://github.com/SKYRPG8957/BBAEBIUS/issues/49)의 첫 작업이다. CP03 47570963b30c의 Contact, FallingBlade, StrikePath, [D04](D04.md)를 사용하며 [C09a의 첫 접촉](https://github.com/SKYRPG8957/BBAEBIUS/blob/7a2ed74694fb/Docs/Noon/C09.md)과 직접 조합했다. 외부 에셋과 추가 라이브러리는 없다.

## A 연결

1. Duel.h 안쪽의 Sand 이름공간에서 Contact.h 다음, Fighter 정의 전에 GearStress.h를 한 번 포함한다. 전투원마다 GearStress gear를 두고 지급할 때 gear.equip(boutId, actorId, weaponId, shieldId)를 호출한다. 0번 전투원은 유효하다. 장비 번호 0은 미장착이다. 화면에 보이는 슬롯과 무기 종류를 개체 번호로 쓰지 않는다. 같은 지급을 반복해도 손상이 사라지지 않는다. 장비를 바꾸면 교체한 쪽만 초기화하고 결투나 전투원 번호가 바뀌면 둘 다 초기화한다. 4-1에서 교대할 때 gear도 전투원과 함께 옮긴다. 파손된 물건은 결투 중 재지급하지 않는다.
2. C09a의 Strike가 참이고 실제로 막은 경우에만 아래처럼 호출한다. Guard와 Parry만 받는다. Hit.touch.time이 가리키는 자세의 손잡이, 해당 날의 끝, 검 단면의 ±Y 방향을 넘긴다. 월드 위치는 m, 단위축은 회전만 적용한다. Unreal 소켓의 cm를 m로 바꾸되 Hit.touch는 이미 m와 m/s다. 상대속도는 날의 접점 속도에서 상대 접점 속도를 뺀 벡터다. 법선은 상대 바깥을 향한다. 손잡이에서 칼끝으로 향하는 장축만 있으면 날 방향은 빈 벡터를 보낸다.

```cpp
using G = Sand::GearStress;
const G::Frame frame{shieldGripM, shieldX, shieldY, shieldZ};
const auto weapon = G::weaponFor(Cast.Kit, Sand::BladeMount::mace(Cast.Equipment, Cast.Style));
const auto sample = G::measured(Hit, frame, handM, tipM, swordY, weapon, Other.Kit,
                                attacker.gear.weaponId, defender.gear.shieldId);
const auto r = attacker.gear.strike(defender.gear, sample);
```

3. 별도 시험 표본은 G::Input에 방패 로컬 벡터를 직접 채운다. +X는 위, +Y는 손잡이 축, +Z는 바깥이다. 기본 재질은 목재와 금속 테두리이며 전체 금속은 Material::Metal을 명시한다. 무방비 신체와 그물에는 장비 손상이 없다. owner와 victim은 위치 변경과 무관한 고유 번호다. swing은 공격자별로 단조 증가하며 같은 공격으로 같은 상대를 여러 번 처리하지 않는다.
4. r.accepted는 최초 유효 방어다. 그 순간은 막힌 채로 소비한다. r.shieldBroke 또는 r.weaponBroke는 한 번만 나온다. 다음 방어·방패 찍기와 다음 무기 사거리에는 각각 gear.shieldBroken과 gear.weaponBroken을 적용한다. 팔 손실, 기력·방어 자세 붕괴와 구분한다. 보조무기나 남은 자루의 공격이 가능해야 활성화한다. 기존 소유권, 진행과 보상은 건드리지 않는다.
5. D04에 r.local과 r.dent를 주고 장비별 변형 일련번호는 별도로 증가시킨다. r.crack은 판재 균열 정도, r.ring과 r.scrape는 울림과 긁힘, r.recoil은 반동이다. 별도 상처나 추가 타격음을 중복 발생시키지 않는다. 이미 생긴 균열과 변형은 다음 입력이 0이어도 유지한다.

## 계산 범위

[OpenStax의 운동에너지 식](https://openstax.org/books/university-physics-volume-1/pages/7-2-kinetic-energy)에 법선 방향의 접근 속도만 넣고 상한을 24 m/s로 제한한다. 유효 질량, 부하 계수, 손상 범위와 파손 한계는 게임 조정값이다. [Epic의 Chaos 결합 강도 설명](https://dev.epicgames.com/documentation/en-us/unreal-engine/destruction-overview)을 참고해 국소 하중과 공통 결합부 누적을 구분한다. 방패는 가까운 64 mm 안의 반복 하중을 누적하고 16곳을 넘으면 약한 계산 위치부터 교체한다. 공통 결합부 누적은 계속 남는다. 검은 단단한 외곽에 닿을 때 실제 단면의 넓은 면이 진행 방향과 법선 양쪽을 향하고 손잡이에서 먼 지점에 큰 하중이 걸려야 손상된다. 날 방향을 모르면 검 파손을 생략한다.

## 재현

```sh
c++ -std=c++17 -Wall -Wextra -Werror -O2 -UNDEBUG Tests/gear_stress.cpp -o Saved/gear_stress
Saved/gear_stress
# C08a와 C09a를 적용한 사본에서 추가 검사
c++ -std=c++17 -Wall -Wextra -Werror -O2 -UNDEBUG -DBBAEBIUS_GEAR_C09 Tests/gear_stress.cpp -o Saved/gear_c09
Saved/gear_c09
```

- 30·60·120·144 Hz 독립 검사에서 양측의 C03 접촉은 1회씩이다. 움직이는 방패에 상대속도 14 m/s로 검의 넓은 면이 모서리를 친 설정에서 검 손상 0.560, 방패 0.173이며 같은 타격을 재전달해도 추가 손상은 없다. 같은 교차각으로 한 번 더 강타하면 검이 부러진다. 날이 정렬되었거나 불명인 경우, 손잡이 부근, 찌르기, 가벼운 스침, 패리 표본의 검 손상은 0이다.
- 반지름 0.21 m 지점의 목재를 12 m/s 철퇴로 때린 표본은 세 번째에 파손됐다. 같은 세 타격을 분산하면 0.494, 금속은 0.757이었다. C09a의 실제 유효 시간과 무르밀로 방패 단면 9개를 사용한 12 m/s 검 표본은 방어 0.0972, 패리 0.0048이었다.
- 이 단위는 접촉 계산과 독립 검사까지다. 장비 전환, 실제 전투 복귀, 소리, 화면, UE 5.9 실기는 별도 통합 검수 대상이다. 60 fps 녹화에서 가드 이전 6프레임, 최초 접촉, 이후 1·6·18·60프레임과 다음 방어를 1·3인칭에서 비교한다. 파편이나 파손된 방패가 두 번 나오거나 이전 사정거리·피해·보상이 중복되면 보류한다.
