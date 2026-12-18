# 피격 신호와 장비 재질

이 단위는 실제 피격 직후 기록하는 Fighter::Touch를 읽는다. 강도, 직각 충돌 속도, 날의 미끄러짐, 피격 부위, 방어, 패리, 탈락 상태와 장비 파손을 게임 판정에 되돌려 쓰지 않는다. 좌표 단위는 m, 속도는 m/s다. 민우와 양 팀 아홉 명에게 각각 최근 4건을 보관한다. 상대를 바꿔도 슬롯을 추적하고 같은 타격은 한 번만 읽는다. 빈 스윙에는 바람만 남긴다.

## 장비 연결

A-ImpactAcoustics 설치 후 실제 장비 판정이 있는 피격자마다 같은 프레임의 trigger 호출 전에 아래 함수를 사용한다. Guard가 맞고 Fighter::note가 완료된 시점의 일련번호를 넘긴다. 같은 틱에 상대와 민우가 서로 막았다면 두 피격자에 대해 각각 한 번 부른다.

```cpp
using S=Sand::ImpactRoute::Surface;
using M=Sand::GearStress::Material;
auto Report=[&](const Sand::Fighter& Victim,M Material,
                const Sand::GearStress::Result& Result,unsigned Serial){
    auto Surface=Material==M::Metal?S::Metal:Material==M::Wood?S::Wood:S::Auto;
    Impacts.panels.set(Duel,Victim,Surface,Result,Serial);
};
Report(Duel.a,HeroMaterial,HeroResult,HeroTouch);
Report(Duel.b,RivalMaterial,RivalResult,RivalTouch);
```

이름은 통합 예시다. 일반 살과 갑옷에도 S::Flesh, S::Armor로 실제 재질을 줄 수 있다. 결과가 승인되지 않았거나 일련번호가 다르면 다음 타격으로 넘기지 않는다. 구체적인 재질이 없으면 방패의 기본 판재는 나무, 명중한 금속 테두리는 금속으로 처리한다. 보호도와 검투사 유형으로 흉부와 투구를 추정하므로 실제 바디 재질을 받는 경우보다 부정확하다.

## 회귀

Tests/noon_a_impact_route.cpp를 C++17로 실행한다. 동시 양면 방어, 방패 파손 신호 격리, 각도를 달리한 검날, 동시 다중 부위, 휘두름과 재대상화, 4건을 초과한 오래된 이력 폐기와 재시작을 확인한다.
