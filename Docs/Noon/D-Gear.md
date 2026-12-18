# D-Gear · 장비 판정용 독립 표본

[#49](https://github.com/SKYRPG8957/BBAEBIUS/issues/49) · [CP03](https://github.com/SKYRPG8957/BBAEBIUS/commit/47570963b30c24857e96e66c627711c55bd570b336a55fb8c8345762c4145ade) → [D09](https://github.com/SKYRPG8957/BBAEBIUS/commit/646d2e847811fc6478d0ed887053ccd7c3a104450afcb27909b7a61d902c2645) 위의 검사 전용 자료다. 팀 소스 `FallingBlade::weapon/guard`의 일반 검·철퇴와 원형 방패 충돌 띠, `StrikePath`의 접점, D04 `ArmorResponse`를 재사용한다. 외부 모델·모션·계수·장비 파손 계산은 추가하지 않는다.

## A에게 넘기는 입력

- `Sand::GearTrials::sample(Id::Direct, false)`처럼 읽는다. `true`는 공격자와 피격자를 교대하고 장비 ID를 따로 둔 독립 실행이다. 두 경우 모두 피격 장비의 로컬 축을 쓴다. 지지점 `support`는 방패 손잡이 중앙 원점이다. `touch.point`, `grip`, `tip`은 m, 법선은 바깥 방향, `relative`는 날 속도에서 피격면 속도를 뺀 m/s다. `edgeDirection`은 자루와 직교하는 날 방향이고 철퇴·그물은 0이다. 맨몸에는 방패 지지점이 없다.
- [C09a](https://github.com/SKYRPG8957/BBAEBIUS/commit/7a2ed74694fb0c2339e55dc74c69f6c06dcebe5cb3061ff688c2904de51b5120)에서 들어오는 한 번의 `Hit.touch`와 같은 시각의 손·끝·날을 같은 좌표계로 옮겨 비교한다. 위치에만 평행이동을 적용한다. 모의 입력의 `bone`은 띠 인덱스다. 실제 메시 재질과 소켓은 A가 조회한다. 맨몸·헛침·이탈·그물·중복은 양쪽 장비 손상 0이다. 맨몸의 신체 판정은 별도다.
- `row.expect`와 `orders`는 단언용으로만 읽는다. 장비 계산에 넘기는 값은 도구·표면·초기 상태·접촉·부착 위치와 식별자다. `Miss`부터 `OtherBoard`까지 매번 독립 초기화한다. `First`부터 `Restart`까지는 같은 장비 상태를 이어간다. `LastBlock` 직전에만 A의 임계 직전 목재 상태를 주입한다.

## 대조와 인수 조건

|표본|달라지는 값과 기대 결과|
|---|---|
|Glance / Parry / Direct|상대속도 크기 8로 고정, 법선 접근은 0.5 / 8 / 8. 스침은 긁힘만, 패리는 같은 정타보다 낮은 방패 하중을 기대한다.|
|Direct / Metal / Centre / OtherBoard|같은 점에서 목재 패임과 금속 함몰을 구분한다. 별도로 중앙 지지부와 반대 판재를 친다. 한 지점의 손상이 반대편으로 옮겨가면 실패다. 금속 표본은 재질 비교용 가정이다.|
|Clean / TwistNear / TwistFar|테두리 정타의 날 방향과 접촉 거리를 분리한다. 비틀린 먼 공격의 굽힘이 정렬된 먼 공격과 비틀린 가까운 공격보다 커야 한다. 손에서 날 중심선 접촉점까지 1.05 / 0.30 / 1.05 m다.|
|Worn / WornGlance / BareChest|손상된 검의 강한 옆 충돌만 파손 후보로 둔다. 전환 무장으로 계속 싸울 수 있어야 하며 스침과 맨몸에는 검 파손이 없어야 한다.|
|First → Duplicate → Repeat → Swap|같은 공격의 다음 프레임은 무효, 새 공격 번호는 같은 곳에 누적, 다른 방패 ID는 초기 상태다.|
|LastBlock → Lost → Restart|한계를 넘긴 한 번만 방어, 이후 같은 방패는 막기·찍기 불가. 새 결투는 같은 지급 ID와 공격 번호 1로 다시 시작한다. D04는 `equip`에서 결투 번호만 바꾸면 기존 변형을 유지하므로 결투 초기화 시 새 인스턴스 또는 복원된 지급 상태를 쓴다.|

30·60·120 Hz × 양측 × 22표본이다. 각 조건에서 이동하는 두 물체의 위치를 복원해 `StrikePath::sample`을 호출했다. 그물은 날 검사를 건너뛰며, 헛침·이탈·이미 소비한 프레임을 제외한 18건씩 총 108회가 한 번씩 검출됐다. 재호출은 모두 거절됐다. 이탈은 접점부터 시작한다. 30 Hz에서 반 프레임 되감으면 검이 반대쪽까지 넘어가 가짜 진입이 생겼다. D04도 같은 지점의 증가·중복 거절·반대편 불변·교체를 통과했다. 단일 띠로 격리한 검사이며 전체 방패의 최초 접촉, 파손과 무장 전환의 결과는 A의 통합 검사가 남아 있다.

## 재현과 한계

Windows에서 `clang++ -std=c++17 -O2 -Wall -Wextra -Werror -UNDEBUG Tests/noon_d_gear.cpp -o Saved/d_gear` 후 `Saved/d_gear`을 실행한다. 같은 옵션의 GCC 13.3과 Clang `-O1 -fsanitize=undefined -fsanitize-trap=all`로도 검사했다. CP03 원본은 `Tests/stand_silhouette.cpp:74`의 구형 관중석 API에서 컴파일이 중단된다. 전체 `bash Scripts/test.sh`는 별도 검수용 사본에 [A-CP4 검사 두 개](https://github.com/SKYRPG8957/BBAEBIUS/commit/da957cffad55ae5abc9f70e9c8762a48f1e100f9737a91d34405becd583ed09b)를 적용해 실행한다. 해당 파일은 D 브랜치에 포함하지 않는다.

이 PC에는 UE 5.9 개발 빌드와 전용 자료가 없다. `ArenaMode.cpp`의 장면 검사는 Shipping에서 제외된다. 개발 실행본에 `-ArenaImpactCheck -UseFixedTimeStep -FPS=60 -ResX=1920 -ResY=1080 -windowed`로 3_052 방어를 확인한다. 별도 `-ArenaShieldTest`로 Shield1·3의 038과 0·2의 216~243을 확인한다. 파손 연결 뒤 첫 한계 돌파 전후 한 프레임과 1.5초 뒤에도 양 시점에서 팔과 방패가 복제되지 않는지 확인한다. 실제 화면과 소리는 A·B가 동일 카메라에서 기본·성능 우선, 정상·느린 재생으로 비교할 때까지 검토 대기다.
