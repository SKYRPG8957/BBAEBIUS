# 근접 타격음 연결과 청취

A-ImpactRoute 다음에 적용한다. ArenaMode.cpp에서 기존 ArenaMix 헤더와 함께 ImpactAcoustics.h를 포함하고, FArenaRuntime에 다음 상태를 한 개 둔다.

```cpp
Sand::ImpactAcoustics Impacts;
```

Audio의 기존 Mixer.trigger 호출 한 곳을 아래로 교체한다. SceneSound로 대사 시작 여부를 결정한 뒤 호출한다. 이전 trigger를 함께 부르면 발소리와 타격이 중복된다. 그대로 유지할 부분은 Mixer.listen, Mixer.render, MixVoices, 관중·상점·음악의 처리 순서다.

```cpp
Impacts.trigger(Mixer,Duel,Title,Paused,Transition,Track.voices.active());
```

실제 방패 재질 및 파손은 A-ImpactRoute의 panels.set으로 넘긴다. 재질별 원음 시작점을 잘라 첫 충격을 맞추고, 날을 세워 친 정도와 미끄러짐에 따라 충격과 마찰 비중을 구분한다. 기존 48kHz 스테레오 믹서 안에서 첫 두 층만 양 귀 사이 지연과 감쇠를 준다. 최대 6건의 시작음을 먼저 배치하고 28개 슬롯 중 4개는 기존 효과에 남긴다. 채널이 부족하면 기존 녹음을 끊지 않고 새 장식음을 생략한다. 기존 잔향과 효과음 볼륨을 이용한다. 피해마다 64ms 뒤에 붙이던 숨은 제거하고 기존 호흡 주기를 유지한다. 대사가 재생 중이면 타격음과 고역을 낮춘다. Close.fol이 없다면 기존 합성음으로 돌아간다.

## 검사와 청취

Tests/noon_a_impact_acoustics.cpp를 C++17로 빌드한다. 저장소 루트에서 다음처럼 실게임용 원음을 사용한다.

```powershell
./impact.exe Source/Studio/Foley/Close.fol impact.s16
ffmpeg -f s16le -ar 48000 -ac 2 -i impact.s16 impact.wav
```

0.8초 간격으로 바람, 나무, 금속, 갑옷, 살, 둔기 강타, 목재 방패 파손, 금속 파손을 듣는다. 6.4초부터 같은 종류의 베기 여섯 번이 0.5초씩 이어진다. 두 귀의 도달 순서, 첫 12ms 에너지, 잔향, 동시 방어와 중복 방지, 22개 기존 호흡 채널 보존, 무음, 합성 대체, 테스트용 BVO1 재생과 16비트 상한을 검사한다. 합성 BVO1은 목소리의 실제 명료도 측정용이 아니다. 실제 팀 대사 은행이 없으면 그 균형은 미검증으로 둔다.

손상된 방패와 빈 스윙, 카메라 양쪽에서 새 Development 영상을 확인한다. 기존 -ArenaReel은 24kHz 모노여서 좌우 확인에는 이 스테레오 샘플이나 게임 장치 출력이 필요하다. 헤드폰용 양 귀 보정은 개별 HRTF를 대체하지 않는다.

## 출처

기존 Source/Studio/Foley/README.md에 수록된 CC0 1.0 원음과 가공본만 사용했다. Fantozzi, Kenney, kibibu의 녹음을 새로 배합했다. 원본 파일과 배포 방식은 변경하지 않았다.
