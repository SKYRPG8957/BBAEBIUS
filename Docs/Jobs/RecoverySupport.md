# B2 · 쓰러진 자세에서 일어나기 전 손과 발 지지

기상 동작 전용 `Sand::RecoverySupport`를 전투원마다 하나씩 둔다. `FPerformer::Update`에서 `SupportInput::from(F)`을 만든 뒤 실제 지면 접촉 여부와 기울기를 채운다. `orientation`은 Trauma의 구르기·앞·뒤·오른쪽·왼쪽(0~4)이고 `uphill/rightUphill`은 전방과 오른쪽이 올라가는 각도(rad)다. 좌우 인덱스는 0과 1이다.

- 새 낙상 시퀀스와 라운드에서 `reset()`한다. 공중에서는 `grounded=false`로 둔다. 착지 후 `update(Dt, in)`에 경과 초를 준다. `interrupted`가 켜지면 진행을 멈추고 상실한 지지는 즉시 해제한다.
- `CastMotion.cpp`의 Crawl 보정에 앞서 손바닥·무릎·발바닥의 접촉 가중치와 몸통 잔여분 `torso`를 복사한다. `height`는 기상 혼합값이다. 팔 하나와 양쪽 무릎·발이 필요하며 경사 합성각이 0.55rad를 넘으면 포복을 유지한다. 한 다리로 버티는 Hop은 남은 발만 쓴다.
- `guardScale`은 기존 방어 동작을 줄이는 계수다. 전투 규칙의 방어 허용 여부나 피해 판정을 바꾸지 않는다. 사망·머리 상실·탑승은 Off로 모든 보정을 끈다. 시간과 경사 한계는 게임 연출값이다.

30·60·120Hz에서 손발과 무릎의 64개 조합, 좌우 반사, 단계 순서, 숙련도, 접촉 변화량을 검사했다. 중단·재개, 한쪽 다리로 버틴 뒤 낙상, 양다리·머리 상실도 따로 확인했다. 실제 발판과 무릎 관통은 통합 후 확인한다.

저장소 루트에 `Saved`를 만든 뒤 `c++ -std=c++17 -O2 -Wall -Wextra -Werror Tests/recovery_support.cpp -o Saved/recovery_support`로 빌드하고 실행한다. 독립 C++17과 UBSan 검사를 통과했다. 공통 호출부와 에셋은 변경하지 않았다. UE 5.9 빌드와 PIE는 미검증이다.
