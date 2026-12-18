# A · #49 무기 절단면 보존

`WeaponRemnant.h`의 길이 규약을 사용한다. `GladiatorGear.h::primaryGear`와 `Armory.inl::Equip`의 금색 강화 장식을 모두 적용한 M을 보존한다. 원점은 `hand_r`에 붙는 실제 무기 피벗이고 +Z가 날끝 쪽이다. 모든 위치는 로컬 미터다.

```cpp
Sand::WeaponFracture::Pieces Parts;
const bool Usable = Sand::WeaponFracture::split(M, Kit, Mace, Parts);
```

- `Parts.held`에는 손잡이와 남은 날 또는 자루가 있다. `Parts.free`에는 실제로 떨어지는 날끝, 창촉과 장대, 철퇴 머리가 있다. 두 조각은 같은 원본 좌표를 쓴다. 원본 또는 출력을 다른 스레드에서 변경하지 않는다.
- 절단선을 따라 원본 삼각형의 교차 위치를 구한다. 금속의 작은 깨짐과 나뭇결의 균열을 기존 변 위에 만든다. 강화 장식은 각각의 중심축에서 별도로 닫는다. 양쪽 절단면의 모양은 같고 법선과 감김 방향은 반대다.
- `piece.source[i]`의 `a,b,t`는 원본 정점과 보간 계수다. 기존 코너는 같은 인덱스이고, 새 교차점의 UV는 원본 섹션에서 `UV[a]+(UV[b]-UV[a])*t`를 쓴다. 음수 인덱스는 새 절단면이다. 원본 색상과 재질 번호를 유지하고 절단면에만 목재나 금속 색을 더한다.
- `center`는 표면적을 기준으로 정한 피벗이다. 메시와 `hull[0..groups-1].points`에서 동일하게 빼고 월드 위치로 보상한다. 한 조각이 여러 볼록 형상으로 이루어질 수 있다. 시카는 굽은 구간을 셋으로, 삼지창은 중앙과 양옆의 가지·갈퀴를 다섯 부분으로 나누었다. 전체 길이 비율로 모든 정점을 줄이면 손잡이와 판정이 맞지 않는다.
- `mass`는 조각별 게임용 kg 값이다. 투석 장비, 잘못된 메시, 원본과 출력이 같은 호출을 거절한다. 손에 남긴 무기의 C09a 판정은 `WeaponRemnant::trim`을 적용한다.

`zig c++ -std=c++17 -Wall -Wextra -Werror -O2 -UNDEBUG Tests/weapon_fracture.cpp -o weapon_fracture.exe`로 컴파일한 뒤 실행한다. 원본과 강화 장비 14조합에서 원본 코너·색·총 표면적, 양쪽 절단면 쌍, 질량과 유효 길이, 지지점 4,480자세를 확인했다. 최종 표본의 최대 높이 오차는 0.214mm였다. 실제 Chaos 충돌과 손 자세, 재질·UV 조명은 UE 통합 후 확인한다.
