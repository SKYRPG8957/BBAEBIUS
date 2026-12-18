# 피격 시 팔의 짧은 감속과 시야 보존

A-ImpactRoute가 필요하다. ImpactCadence.h를 포함하고 FArenaRuntime에 Sand::ImpactCadence Cadence를 둔다. 공용부 통합 시 Blade.sample 또는 Blade.cancel 직후 한 번 호출한다. 표시된 활성화 조건에 기존 자동 촬영 제외 조건도 반영한다. A-ImpactAcoustics 없이 단독 연결할 때는 마지막 인자에 빈 Sand::ImpactRoute::Panels를 넘겨도 된다.

```cpp
const bool LiveImpact=!Runtime->Title&&!AtCourt&&!ShowingBoss&&!Runtime->Arrival.active()&&
    Game.traceMelee&&!Runtime->Verify&&!Runtime->InputTest&&!Runtime->Reel;
Runtime->Cadence.step(Game,Dt,Runtime->Director.Mode,LiveImpact,
    Runtime->Blade.shift(Game),Hero.Pose,Rival.Pose,Runtime->Impacts.panels);
```

FieldCamera::Correction 이후에 있던 Blade.shift 적용 한 곳을 다음으로 교체한다. 첫 번째 인수부터 좌표 단위는 m이고, UE 장면 쿼리만 cm다. 축소 계수는 0에서 1까지며 step 마지막 선택 인자다. 1이면 추가 이동은 없다.

```cpp
auto ImpactSweep=[&](Sand::V From,Sand::V To){
    FHitResult ContactWall;
    FCollisionQueryParams ImpactQuery;
    if(Hero.Skin)ImpactQuery.AddIgnoredActor(Hero.Skin->GetOwner());
    const bool HitWall=GetWorld()->SweepSingleByChannel(ContactWall,WorldPoint(From),WorldPoint(To),
        FQuat::Identity,ECC_Camera,FCollisionShape::MakeSphere(8.f),ImpactQuery);
    return HitWall?FMath::Max(0.f,ContactWall.Time-.02f):1.f;
};
const FVector ContactOffset=WorldPoint(Runtime->Cadence.place(Game,
    FFallingWeapon::Point(Eye),FFallingWeapon::Point(Aim),
    Runtime->Blade.cursor.capture,ImpactSweep));
Eye+=ContactOffset;
Aim+=ContactOffset;
```

## 동작과 한계

기존 Slow는 일반 플레이에서 전역 감속이 적용되지 않고 비플레이어 연출에서는 .26배의 경과시간을 사용한다. 그 값을 바꾸면 기존 자동 녹화 길이까지 달라진다. 이 단위는 전역 시간, 조준, 피해, 피격자, FOV를 그대로 둔다. 실제 칼날이 닿아 판정이 닫힌 스윙 하나에서 현재 공격 테이크만 짧게 감속하고 150ms 안에 기존 시점으로 복귀한다. 취소, 다음 공격, 넘어짐, 사망, 말과 구르기는 감속에서 제외한다. 기존 손목 반동은 큰 쪽 한 번만 사용한다.

이미 있는 MotionComfort의 민우 피격 효과와 겹치면 추가 반동을 줄인다. 두 타격이 동시에 있으면 가장 강한 한 방향만 쓴다. 자유 시점은 이동하지 않는다. 이동 상한은 1인칭 3.2mm, 3인칭 9mm, 먼 시점 12mm, 승마 5.5mm 이하다. 중앙 조준과 방패를 든 상태는 좌우 이동을 더 줄인다. 반동 경로는 최종 카메라 기준으로 다시 검사한다.

Tests/noon_a_impact_cadence.cpp를 C++17로 실행한다. 30~240Hz, 네 카메라, 승마 여부, 차단·부분 차단, 일시정지, 동시 피격, 재시작을 대조한다. 실제 Game::measuredHit와 PerformanceCue::actor 경로로 같은 스윙의 재명중 차단, 시계와 체력 보존을 확인한다. 일반 60Hz 표본의 기본 시점 이동은 7.20mm, 최대 포즈 지연은 26.2ms였다. 1인칭은 2.56mm와 15.7ms였다. 실제 UE 시야에서 벽 바로 옆, 방패를 든 상대, 1인칭 조준과 휠 홀드의 가림은 직접 확인해야 한다.
