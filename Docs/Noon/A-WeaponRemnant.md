# A · #49 부러진 무기 길이

`Duel.h`의 `namespace Sand` 안에서 `#include "Contact.h"` 직후 `#include "WeaponRemnant.h"`를 추가한다. 손 컴포넌트의 +Z 축을 따라 실제 표시되는 길이와 피격 캡슐 끝을 일치시킨다.

| 무기 | 원래 길이 | 남은 길이 | 남은 공격 |
|---|---:|---:|---|
| 직검 | 1.140 m | 0.480 m | 짧은 검 |
| 시카 | 0.940 m | 0.420 m | 굴곡 전의 짧은 날 |
| 철퇴 | 0.950 m | 0.570 m | 자루 둔타 |
| 장창 | 1.880 m | 0.820 m | 나무 자루 둔타 |
| 삼지창 | 1.794 m | 0.820 m | 나무 자루 둔타 |

- `Fighter::reach()`는 `gear.weaponBroken && move!=Bash && move!=Net && throwing==Throw::None`일 때 `WeaponRemnant::profile(school,weapon!=0).loss()`만 빼서 몸의 이동과 말의 전진량을 유지한다. `.blunt`가 참인 잔여 무기는 둔타로 평가한다. 투석과 그물, 방패 공격을 유지한다.
- `Armory.inl`의 `BladeMount::present`, `solve`, `clearTip`에서 각 `FallingBlade::weapon(...)` 직후 같은 첫 세 인자에 `f.gear.weaponBroken`을 더해 `WeaponRemnant::trim(...)`을 호출한다. `solve`에서 `club`의 조건에 `&&!f.gear.weaponBroken`을 더한다. 기마전의 머리·손바닥 여유도 줄어든 실제 무기 범위를 사용한다.
- `EdgeRig.inl`의 `FFallingWeapon::Collect`에서도 로컬 캡슐 생성 직후 월드 변환 전에 `Sand::WeaponRemnant::trim(Frame,Attacker.Kit,Mace,Source.gear.weaponBroken);`을 호출한다. 파손된 프레임에서는 과거 온전한 끝점과 축소된 현재 끝점을 쓸어 공격하지 않도록 해당 공격자의 `Live.cut()`과 `Sweep.reset()`으로 직전 형상 기록을 끊는다. 이미 소비한 타격의 중복 방지 기록은 유지한다.
- 기하를 만드는 병종과 무기 선택 규칙은 `GladiatorGear.h::primaryGear`와 일치한다. 무르밀로와 세쿠토르는 복장 번호로 철퇴가 선택돼도 직검을 든다. 절단 위치와 떨어진 물체의 질량은 게임 연출용 값이다.

`zig c++ -std=c++17 -Wall -Wextra -Werror -O2 -UNDEBUG Tests/weapon_remnant.cpp -o weapon_remnant.exe`로 컴파일하고 실행한다. 7개 병종과 양쪽 무기 플래그에서 실제 메시 높이, 사라진 끝과 갈퀴를 쓸어 맞히지 않는지, 잔여 구간 타점과 몸체 보존을 확인한다. UE 자세·시점과 게임 내 피해 조정은 통합 후 확인한다.
