# A · #50 관중 반응과 왕의 재촉

`Spectacle::step`을 기존 한 곳에서 호출한다. 원래 D2의 관중 파동과 F1의 꽃을 사용한다. 타이틀, 연출과 대기열 복제를 피하려고 한 장면에서 한 번만 갱신한다.

```cpp
Runtime->Spectators.step(Game,Runtime->InputTest?1.f/60:Dt,Runtime->Title,
    !Runtime->Arrival.active()&&!ShowingBoss,&Runtime->Gravel.Floor);
Sand::Spectacle::Event E;
while(Runtime->Spectators.next(Runtime->LastCrowdEvent,E)){
    // Dispatch only the events used by this presentation layer.
}
```

`LastCrowdEvent`는 런타임에 한 번 0으로 초기화한 unsigned다. 자막·소리 등 독립 소비자는 각자 커서를 둔다. `event`는 가장 최근 사건이고 `next`는 다음 프레임에도 직전 16개를 순서대로 읽는다. 장면 전환·재시작 때 과거 이력을 폐기하며 순번은 재사용하지 않는다. 일시정지는 호출을 건너뛰거나 dt를 0으로 준다. 4번째 인자 false는 인트로·보스 소개 등 장면 전환용이다. Reward 첫 프레임은 기존 승리 파동이 필요하므로 true를 유지한다.

|필드|값|
|---|---|
|serial, bout, at|고유 순번, 결투 번호, 결투 시간(초)|
|kind|enum class Spectacle::Reaction|
|zone, side|공격 부위와 피격자의 왼쪽 0, 오른쪽 1. 해당 없으면 -1|
|point, strength|월드 m와 0~1 강도|
|line|King 전용 UTF-8 정적 자막. 나머지는 nullptr|

- 접근·진입은 제외한다. 7m 안에 처음 맞서거나 유효타·막기·받아치기가 발생하면 교전으로 본다. 빗나간 공격을 반복하거나 그 뒤 달아나도 시간이 쌓인다. 강제 넘어짐, 얼어붙은 결투 시계, 긴 프레임 정지에는 재촉 시간이 쌓이지 않는다.
- 교전 중단 7초 후 Jeer, 10.5초 후 실제 좌석에서 닿는 위치에 한해 Stone, 첫 착지 때 Landing, 14초 후 King을 낸다. 연속 지연 중 각각 17·28·39초 간격으로 제한한다. King은 4문장을 순환한다. 팀 음성 `king.urge`가 준비되기 전에는 `UTF8_TO_TCHAR(E.line)`을 사용한다.
- 받아치기는 기존 23송이다. 직후 1.4초 안의 유효 반격은 Counter로 일어서기와 함성을 강조한다. 피격 없이 2.4초 이내 간격으로 3회 유효타를 넣으면 Streak으로 가까운 관중이 12송이까지 던진다. 승리는 기존 76송이 Victory, 패배는 전 구역 야유 Defeat다. Champion에서 Reward로 넘어갈 때 중복되지 않는다.

`Tests/noon_a_stand.cpp`에서 30~240Hz, 시계 중단과 재시작, 플레이 상태, 동시 소비·이력 초과, 반격과 연속타, 자막 순환을 검사했다. 기존 `crowd_integration`, `audience`, `technical`, `crowd_wave`, `match_timeline`, `noon_c06`도 통과했다. 관중석의 빈 자리 개수와 이벤트 수를 구분해 UE의 멤버 가림 오류 C4458을 수정했다. 꽃을 던질 때 이벤트 수가 변하지 않는지도 검사한다. BCW2의 비공개 관중 자료는 독립 검사에서 합성 표본으로 대체해 화면 품질은 미판정이다.
