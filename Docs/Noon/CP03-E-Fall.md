# CP03-E-FALL · 피격 방향과 사망 컷, 낙하·자막 여백

[#40 첫 항목](https://github.com/SKYRPG8957/BBAEBIUS/issues/40) · [CP03 기준](https://github.com/SKYRPG8957/BBAEBIUS/commit/47570963b30c24857e96e66c627711c55bd570b336a55fb8c8345762c4145ade) · 공통부 연결 및 UE 5.9 실기 검토 대기

## 사망 연출과 연결 지점

CP03은 직전 카메라에서 충격 방향의 옆을 본 뒤 회상에서 고정된 남쪽으로 바꾼다. 새 Fall은 마지막 수평 피격 방향을 우선하고, 남아 있지 않으면 이미 기록한 낙상·이동·배우 후방 순으로 선택한다. 기존 카메라 호출만으로 방향 유지와 완만한 상승이 적용된다. 판정과 보상, 녹음, 갑옷·장비 소유권에는 변화가 없다.

A는 [Impact](../../Source/BBAEBIUS/Impact.inl)의 15개 몸체·14개 제약, [Performer](../../Source/BBAEBIUS/Performer.inl)의 기존 낙상과 [Armory](../../Source/BBAEBIUS/Armory.inl)의 1회 장비 낙하를 유지한다. 전투원에게 사망 뒤 애니메이션을 다시 틀지 않는다. Runtime에 `Sand::StoryEpilogue::LastMotion LastFall;` 한 개를 두고 Hero.Update와 Hero.Weapons 뒤, 사망 직후부터 아래를 호출한다. 0.85초 뒤 회상 진입 시점까지 기다리면 이완을 놓친다.

```cpp
if (Game.extendedStory && Hero.Skin && Hero.Fallen) {
    Runtime->LastFall.release(Game, Hero.Skin->IsSimulatingPhysics(TEXT("pelvis")), Runtime->Paused,
        [&](const char* bone, Sand::V v) {
            const FName site(bone);
            if (Hero.Skin->IsSimulatingPhysics(site))
                Hero.Skin->AddImpulse(WorldPoint(v), site, true);
        });
}
```

속도 변화량 단위는 m/s이고 WorldPoint로 cm/s로 변환한다. 첫 0.25초 안에 1회만, 즉시·지연 사망과 좌우, 이전 낙상, 가용 팔·다리별로 적용한다. 이미 떨어진 검·방패와 몸통은 건드리지 않는다. 공통부의 다른 보정이 같은 본을 이미 맡았다면 두 번 적용하지 않는다.

프레임 여백 보정이 필요할 때는 기존 smoothed FallenFocus와 가용 머리·골반·발·손 및 분리된 장비의 실제 월드 좌표를 100으로 나눈다. `Curtain.follow(Game, focus, points, count)`가 반환한 eye와 aim을 각각 WorldPoint로 되돌려 기존 고정 Offset 블록을 교체한다. 하단 자막용 여백은 세로 반경의 33%다. 2.4 m 밖으로 날아간 물건은 제외한다. 관객석·벽·교량과 카메라 충돌은 A의 실기 확인이 필요하다.

## 엔딩과 소리

#35 전용 컷을 보존하고 시작 카메라를 배우 쪽으로 당겼다. 배경 회랑은 가까이 두고 아치 분할을 14에서 24로 늘렸다. 첫 재가 부리 부근에서 내려와 죽에 닿는 7.55초에 음향을 맞췄다. 그릇 컷의 시선을 숟가락 쪽으로 넘기며 바람을 줄인다. 안개 전역 설정은 유지했다.

정식 녹음 사용권을 확인할 자료가 없어 원음은 포함하지 않는다. 48 kHz 모노 int16의 Death는 0.60~7.15초(314,400프레임), Plea는 13.15~17.06초(187,680프레임)다. 17.06초를 정수로 버릴 때 마지막 한 샘플이 사라지는 문제를 고쳤다. 두 구간 모두 무음·자막과 시험음 마지막 프레임을 검사했다.

## 검수 요청

`BBAEBIUS.exe -ArenaNoonCheck -RenderOffscreen -windowed -ForceRes -ResX=1920 -ResY=1080 -NoSplash -unattended -log` 및 2520×1080에서 N190·267 사망, N365·412·453 엔딩, N488 정리와 `python -B Tests/noon_a_ed.py <폴더>`를 확인한다. 자동 사망은 마지막 공격이 없다. 실제 좌우·전후 피격과 출혈로 사망하는 경우도 각각 촬영한다. 사망을 0으로 둔 60fps 영상에서 0~15프레임의 이완, 51프레임 전후 시점, 87~480프레임의 자막, 522프레임 부근 종료를 같은 입력의 기본·성능 우선, 정상·0.25배로 비교한다. 회상 중 재충격·중복 낙하·팔다리 복원·보상 발생은 반려다. 전체 엔딩 1.92·3.35·7.55·9.65초에는 유골함 부리부터 그릇과 숟가락까지 잇는다.

30·60·120 Hz에서 768회 단발 이완과 15,040개 구도의 전신·장비 여백을 확인했다. 최초 Diner·Score를 함께 넣은 별도 사본에서도 C++ 128종과 Python 5건을 확인했다.

## 재현과 검사 범위

```sh
mkdir -p Saved
c++ -std=c++17 -Wall -Wextra -Werror -O2 -UNDEBUG Tests/cp03_e_fall.cpp -o Saved/test-cp03_e_fall
Saved/test-cp03_e_fall
```

Windows x64 Clang C++17에서 위 검사를 실행했다. 고정 CP03 원본의 구형 관중석 검사에서 `gallerySeatAngle`을 찾지 못한다. 별도 사본에 [A-CP4](https://github.com/SKYRPG8957/BBAEBIUS/commit/da957cffad55ae5abc9f70e9c8762a48f1e100f9737a91d34405becd583ed09b)의 `Tests/noon_a_cp4.cpp`와 `Tests/stand_silhouette.cpp` 두 파일만 대입하고 `bash Scripts/test.sh`로 C++ 126종, Python 5건 통과를 확인했다. 그 두 파일은 제출에 포함하지 않았다. UE 5.9 빌드·PIE·패키지 실기 검토 대기.
