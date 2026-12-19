# C-회복 · 판정 종료 뒤 보병의 손 짚기와 후퇴

[배정 및 승인](https://github.com/SKYRPG8957/BBAEBIUS/issues/1#issuecomment-7858140717) · CP06 `c38ec0a16670` · `codex/cp06-downed-5834385438` · A 통합 검토용

**CP06은 기본 끔을 유지한다.** 이 변경은 [자세 계산기](../../Source/BBAEBIUS/DownedRecoil.h)와 [독립 검사](../../Tests/cp06_downed_recoil.cpp)를 제공한다. 공용 호출부, 물리 전환, 승패 시계와 실행본은 그대로다. A의 전투 중 도주·항복, C17과 별개다.

## 현재 실행할 수 있는 시간

CP06에서 이미 확보된 연출 시간은 **0초**다.

1. [Duel.h](../../Source/BBAEBIUS/Duel.h#L109-L113)의 `finish`는 종료 원인을 기록하고 HP를 0으로 만든다. [결투 종료부](../../Source/BBAEBIUS/Duel.h#L1479-L1487)가 교체 상대를 확인한 후 승패와 양쪽 공격 종료를 확정한다. 전투 중 포복은 여전히 공격할 수 있다.
2. [Performer.inl](../../Source/BBAEBIUS/Performer.inl#L928-L955)의 첫 HP 0 프레임에서 바로 `Fallen`이 켜지고 전신 Chaos에 제어가 넘어간다. 다음 프레임은 [초기 반환](../../Source/BBAEBIUS/Performer.inl#L890)한다.
3. [ArenaMode.cpp](../../Source/BBAEBIUS/ArenaMode.cpp#L2208-L2307)의 `Rival.Update`가 먼저 실행되고 [Rival.Weapons](../../Source/BBAEBIUS/Armory.inl#L1789-L1814)에서 장비를 놓는다. 장비 분리가 끝날 때는 이미 전신 물리 상태다. 승리 화면 길이를 재생 시간으로 쓰거나 기존 전환을 늦추지 않는다.

따라서 A가 **판정과 장비 궤적이 모두 고정되고 물리 인계 전인 별도 표현 구간**을 제공할 때만 연결할 수 있다. 한 프레임만 남으면 그대로 건너뛴다. 현재 코드는 이 구간을 새로 만들지 않는다.

## A 연결 계약

- 일반 경기장 1대1 승리 후의 상대 보병 전용이다. 전투원마다 `Sand::DownedRecoil` 하나를 둔다. 게임 스레드에서 판정 확정 뒤 호출하고 애니메이션 작업자에게는 반환한 자세를 값으로 복사한다. 판정용 본·소켓, 무기, 방패, 루트 위치, 이동 속도, HP, 보상은 쓰지 않는다.
- `Window{}`는 비활성이다. 허용하려면 활성 옵션, 확정 시점의 `bout`, `closed`, 추가 피격·처형 불가, 무기·방패와 분리된 표현 경로(`gearClear`), 안전한 접지, **결과 시각 0부터** 확보된 총 시간 `seconds >= 1.50`을 모두 확인한다. 매 프레임 `chaos`에 실제 인계 상태를 전달한다. 수치 또는 권한을 알 수 없으면 기본값을 유지한다.
- `Condition::Incapacitated`, 생존한 승자, 실제 양의 호흡, 잔존 머리와 사용 가능한 발이 필요하다. `hands`는 현재 활용 가능한 왼손 1, 오른손 2의 비트 합이다. 왼팔 상실은 이 값과 무관하게 제외한다. 한 손이면 지지에만 쓰고 손이 없으면 전체를 건너뛴다. 발은 기존 `SupportInput::from`의 실제 좌우 상태를 쓴다. 기마·공중·교량·팀전·별도 보스 연출·즉사·지연 사망은 제외한다.
- `grounded`는 접지와 지지점 두 곳, 손을 뻗을 공간, 이동 범위의 동일 평면을 호스트가 확인한 값이다. 지면 법선과 월드 상향의 내적은 `normalZ`로 준다. 뒤쪽 몸폭 전체를 쓸어 **첫 골반 수직 투영점**에서 장애물까지의 거리를 `rearCm`에 공급한다. 실제 공간 검사는 A의 책임이다. 이 계산기는 예상 관절의 뒤쪽 범위에 12cm 여유를 요구한다.
- 첫 표본에서 지면 위 골반 투영점을 원점으로 고정한다. X는 승자 쪽, Y는 오른쪽, Z는 지면 법선이다. 시작한 뒤 원점과 방향을 따라 움직이지 않는다. 단위는 cm, s, rad다. `Rig`에는 **이미 낮게 앉은** 시작 골반 높이와 좌우 실측 사지 치수를 준다. `joint`는 골반 기준 어깨·고관절 오프셋, `end`는 고정 좌표계의 손목·발목이다. 서 있는 자세에서 강제로 이동시키지 않는다.
- `Game::wait`가 시계다. 67ms보다 늦은 최초 진입, 시계 역행, 다른 상대, 새 접촉, 지지 상실, 재피격 가능, 장비 재부착, Chaos 인계는 해당 결과의 출력을 닫는다. 새 결투는 `boutId`로 구분하며 새 소유자에게 재사용할 때 `reset()`한다.

```cpp
// Persistent per opponent. The owner supplies verified permission and geometry.
Sand::DownedRecoil recoil;
// After resolution, before handing off to physics, including cancellation frames.
const auto pose = recoil.sample(game, window, seatedRig);
if (pose.active()) {
    // Copy only to the isolated presentation pose for this frame.
}
// Outside that branch the owner keeps the original pose and transition.
```

## 자세와 검사

0~0.32초에 팔을 짚고 반대 손을 승자 쪽으로 올린다. 0.34~0.66초와 1.01~1.28초에 골반을 두 번 뒤로 밀며, 그 사이에 체중을 발로 옮기고 지지 손을 다시 짚는다. 1.50초까지 숨을 고르며 낮아진다. `pelvis`는 표현용 위치, `leanBack`과 `lookDown`은 상체 후경과 고개 숙임이다. 좌우 순서는 항상 왼쪽부터다. `Limb::valid`인 관절만 두 링크 회전으로 맞춘다. 손목 목표에는 이동 보간이 이미 반영됐다. `normal`은 손바닥 방향, `weight`는 손목 회전 가중치, `load`는 지지 비율이다. 비활성 프레임에는 이전 표본을 재사용하지 않는다.

```sh
c++ -std=c++17 -Wall -Wextra -Werror -O2 -UNDEBUG Tests/cp06_downed_recoil.cpp -o cp06-recoil
./cp06-recoil
```

- Windows x64, Zig 0.13.0의 Clang C++17에서 신규 검사와 CP06 기존 관련 47종을 실행해 통과했다. 신규 검사는 UB 트랩 빌드에서도 통과했다. A 후보 `b608c43bff1b`의 별도 소스 사본에서 동일 신규 검사를 통과했다. Linux x86-64는 오브젝트 컴파일까지 확인했다.
- 강도 3 × 호흡 3 × 손 조합 3 × 발 조합 3 × 30·60·120Hz의 243조합, 양손 불가, 손바닥 고정 구간의 손목 오차 0.001cm 미만, 링크 길이, 일시정지, 재시작, 인계 및 잘못된 입력을 검사했다. 동일 호출 전후 `Game`의 바이트도 비교했다. 기존 47종에는 `duel`, `field`, `falling_blade`, `gear_contact`, `noon_a_guard_surface`, `veteran_crawl`, `noon_c13c`가 포함된다.
- 전체 회귀 묶음, UE 5.9 빌드, 실제 화면과 프레임 비용은 미검증이다. 연결 후보에서는 손바닥·팔꿈치와 모래, 발·갑옷 관통, 재시작과 최종 Chaos 전환을 촬영한다. 같은 입력의 활성 전후 검날 양끝, 양손, 몸 캡슐, 방패 9구간, 명중·방어·승패·보상 및 장비 분리 프레임을 비교한다. 차이가 있으면 비활성으로 둔다.
- 기존 CP06의 `Duel.h`, `RecoverySupport.h`, `CastMotion.cpp` 두 링크 방식을 참조한 신규 C++ 계산이다. 모션 수치와 검사 좌표는 창작한 게임용 가정이다. 측정된 인체 자료나 실제 재생 결과로 해석하지 않는다. 외부 에셋·라이브러리·녹음과 별도 크레딧은 없다.
