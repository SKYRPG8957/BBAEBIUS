# CP04 앞줄 관객 복식

## 연결

`FrontRow.inl`의 기존 `RailAct.h` 다음에 `#include "RailDress.inl"`을 추가한다. ArenaMode에서는 Performer와 Armory 다음이어야 한다. 기존 `struct FCostume {`부터 구 Dress 함수 끝까지를 다음 선언으로 대체한다.

```cpp
    FRailCostume Costumes[Count];
```

`Update` 안의 `if(!Cast.Skin)`에서 기존 `Mesh Drapes;`부터 `Clothes.Shawl->SetMaterial(0,Fabric);`까지만 삭제한다. 초상화, 개별 키와 손에 관련된 코드는 그대로 둔다. `Dress(Clothes,Figure,Id);` 한 줄을 `Clothes.Dress(Cast,Id);`로 바꾼다. 공용 코드와 팔 던지기 담당자의 적용분은 이 패치에 포함하지 않았다.

## 검수

팀의 RivalDress 패널 도구와 Harness 가슴 치수를 사용한 앞줄 한정 복식이다. 현재 28명 중 12명은 어깨를 가로지르는 천, 10명은 짧은 어깨 덮개를 걸친다. 소매 입구를 열어 팔 방향을 제한하지 않는다. 머리 폭과 길이에 미세한 차이를 준다. 골격을 바꾸지 않는다. 머리천과 머리카락, 소매 시뮬레이션은 이번 중간본에서 제외한다. 옷은 골반과 등뼈 소켓을 따르는 두 컴포넌트다. 자리 재배정 때만 색상을 갱신하며 840석에서 672가지 배색이 나왔다. 금속은 기존 M_Patina 재질을 유지한다.

`zig c++ -std=c++17 -Wall -Wextra -Werror -O2 -UNDEBUG Tests/noon_a_rail_dress.cpp -o dress.exe` 후 실행한다. 옷 하나당 두 파트 합계 최대 3,836삼각형, 28종 모든 삼각형의 방향과 정규화, 허리와 깃 연결부, 배색 검사 통과. UE 코드와 시각은 통합 QA 대기. -ArenaStandCheck 0500, 0538, 0700, 0721, 2448에서 맨가슴이나 검은 바지가 튀어나오거나, 드리운 천이 팔에 걸리거나, 투척 손 오차가 증가하거나, M_Patina가 천에서 금속처럼 보이면 반려한다.
