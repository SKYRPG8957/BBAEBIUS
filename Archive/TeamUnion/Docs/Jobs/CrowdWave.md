# D2 관중석 연쇄 반응

`Source/BBAEBIUS/CrowdWave.h`의 `Sand::CrowdWave`는 경기장당 하나씩 둔다. 전투 상태를 바꾸지 않는 C++17 모듈이다. 이번 변경은 모듈, `Tests/crowd_wave.cpp`, 이 문서까지다. 아래 UE 호출부는 통합 시 연결한다.

## 호출 순서

1. `ArenaMode.cpp`의 `FArenaRuntime`에 인스턴스를 두고 타이틀 진입과 새 라운드 시작 때 `reset()`한다. 일시정지 중에는 갱신하지 않는다.
2. `Terraces.h`의 `Spectacle::step`에서 사건이 발생한 순간에만 `emit(kind, sector, tier, reach, strength)`을 호출한다. 강도는 기본 1이다. 피격에 따른 환호·야유와 번개에 놀라 일어서는 동작은 `Reach::Local`, 승리의 환호와 꽃은 `Reach::Whole`로 제안한다. 위치 각도 `atan2(y,x)`를 [0, 2π)로 맞춰 22등분한 구역 번호(0~21)와 맨 앞 높이 0을 사용한다.
3. `Spectators.step` 다음, `Gallery.React`와 `FrontRow.Update` 전에 `step(Dt, Game.climate.rain, Game.climate.snow)`을 한 번 호출한다. 시간은 게임 초, 비와 눈은 0~1이다. `at(sector, tier)`는 해당 칸의 반응을 반환한다. 범위 밖은 무반응이다.
4. `Gallery.inl`의 12줄은 `tierForRow(Row)`로 높이 0~4에 대응한다. 현재 공유 재질 하나로는 칸별 제어가 어려워 구역과 높이를 구분하는 재질 입력이 필요하다. `FrontRow.inl`에서는 높이 0을 쓴다. 각 칸의 `level[kind]`는 환호(`Cheer`), 야유(`Boo`), 꽃 던지기(`Flowers`), 기립(`Rise`) 동작의 가중치(0~1)다. `ArenaAudio::atmosphere`에는 야유, 환호 순서로 각각 110칸 평균을 전달한다.
5. `arrival[CrowdWave::Flowers]`는 꽃 던지기 반응이 도착한 프레임에만 양수다. 한 번만 소비하고 기존 즉시 투척 호출과 중복하지 않는다. `Spectacle::cast`의 꽃 96개 한도에 맞춰 구역별 투척 수를 배분한다. 지연으로 반응 수명이 통째로 지나면 뒤늦게 투척하지 않는다.

## 전파와 제한

가까운 방향으로 센 구역 간격에 5를, 높이 차에 2를 곱해 더한 값이 거리 d다. 0번과 21번은 이웃이다. 도착 시점은 `0.10 + d / 30`초다. 국소 반응은 d ≤ 12, 전체 파도는 110칸에 도달한다. 거리와 날씨에 따라 강도만 줄어든다. 비와 눈이 각각 최대일 때 배율은 0.65와 0.5이며 동시에 적용되면 곱한다.

종류마다 국소 반응 6개와 전체 파도 1개를 따로 보관한다. 같은 종류의 국소 반응은 d ≤ 7 이내에서 0.6초간 반복을 막는다. 전체 파도는 마지막 칸이 진정되면 다시 받는다. 겹친 반응은 종류별로 큰 값을 쓴다. 잘못된 좌표, 유효하지 않은 강도, 중복 또는 빈자리 부족으로 거절하면 `emit`이 `false`를 반환한다.

## 검증

저장소 루트에서 `Saved`를 만든 후 다음 명령으로 재현한다.

```sh
zig c++ -std=c++17 -Wall -Wextra -Werror -pedantic -O2 -UNDEBUG Tests/crowd_wave.cpp -o Saved/crowd_wave.exe
./Saved/crowd_wave.exe
```

Windows에서 Zig 0.14.1로 통과했다. 30·60·120Hz에서 네 반응의 칸별 최초 도착, 공통 시점의 강도, 최종 진정, 양방향 경계, 반복 제한, 날씨, 초기화와 긴 프레임을 확인했다. `Terraces.h` 및 `ArenaAudio.h`와 함께 컴파일했고, 단언 검사를 켠 `Scripts/test.sh` 4종도 통과했다. 에셋 변경과 미해결 충돌은 없다. UE 5.9 빌드와 PIE의 화면·음향 검증은 남아 있다.
