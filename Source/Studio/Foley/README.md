# 전장 음향

근접 효과음 71개를 48 kHz 16비트 PCM으로 변환했습니다. 발소리는 지면과 왼발·오른발에 따라 달라지며 상대와의 거리와 플레이어의 시선에 따라 지연, 좌우 레벨과 고역을 조절합니다. 관중 함성과 날씨의 배경음에는 기존 합성음이 남아 있습니다. 이 파일은 헤드폰용 HRTF 처리나 전장 전체의 음향 시뮬레이션을 보증하지 않습니다.

## 원녹음

- [Fantozzi's Footsteps](https://opengameart.org/content/fantozzis-footsteps-grasssand-stone) · Fantozzi의 돌바닥과 모래 발소리 12개
- [RPG Audio](https://kenney.nl/assets/rpg-audio) · Kenney Vleugels의 천, 가죽, 칼, 금속과 문 효과음 19개
- [Breathing Tired](https://opengameart.org/content/breathing-tired) · mikeask의 호흡을 나눈 세 구간

원녹음은 [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/)으로 배포된 자료입니다. 효과음은 자르기, 대역 제한, 속도 변경과 레이어링을 거쳤습니다. 이 버전은 금속 용기 3개를 kibibu의 [Sword Dings](https://freesound.org/people/kibibu/packs/1383/) 중 [1](https://freesound.org/people/kibibu/sounds/22425/), [2](https://freesound.org/people/kibibu/sounds/22426/), [3](https://freesound.org/people/kibibu/sounds/22427/)의 48 kHz 공개 미리듣기 음원으로 교체했습니다. 검에 금속 손잡이를 부딪힌 녹음으로 날이 울리는 층을 만듭니다. 나머지 Kenney 음원은 16개입니다. 민우 역 배우의 실제 목소리 녹음은 포함하지 않았습니다.

## 새로 만든 타격음

34번부터 70번까지 37개는 직접 합성한 소리입니다. 나무 방패 6, 금속 울림 6, 갑옷 5, 베기 5, 둔기 4, 가벼운 휘두름 4, 무거운 휘두름 4, 쓰러짐 3개입니다. 재질마다 울림 주파수와 감쇠를 계산하고, 아래 Freesound CC0 녹음을 질감으로 얇게 섞었습니다. 센 타격일수록 무거운 쪽 샘플을 고르고, 바로 앞의 두 소리는 다시 쓰지 않습니다.

[SamsterBirdies 353708](https://freesound.org/people/SamsterBirdies/sounds/353708/), [CogFireStudios 547038](https://freesound.org/people/CogFireStudios/sounds/547038/), [TheBuilder15 434896](https://freesound.org/people/TheBuilder15/sounds/434896/), [mihnelis 867740](https://freesound.org/people/mihnelis/sounds/867740/), [loudernoises 334169](https://freesound.org/people/loudernoises/sounds/334169/), [JohnBuhr 326839](https://freesound.org/people/JohnBuhr/sounds/326839/), [JohnBuhr 326842](https://freesound.org/people/JohnBuhr/sounds/326842/), [magnuswaker 522091](https://freesound.org/people/magnuswaker/sounds/522091/), [NeoSpica 504615](https://freesound.org/people/NeoSpica/sounds/504615/), [SoundDesignForYou 649970](https://freesound.org/people/SoundDesignForYou/sounds/649970/)

## 다른 PC에서 듣기

이 폴더에서 C++17 컴파일러와 FFmpeg로 9초짜리 비교용 클립을 만듭니다. 이 테스트는 실제 게임의 믹서에 정해진 순서로 이벤트를 보냅니다. 게임은 시작할 때 Close.fol을 한 번 불러옵니다. 전투 시에는 48 kHz 스테레오로 재생하고 -ArenaReel 녹화는 24 kHz 모노로 저장합니다. 음원 파일이 없거나 손상되면 기존 합성음으로 돌아갑니다.

```powershell
g++ -std=c++17 -O2 Listen.cpp -o "$env:TEMP/Listen.exe"
& "$env:TEMP/Listen.exe" Close.fol "$env:TEMP/Listen.s16"
ffmpeg -f s16le -ar 48000 -ac 2 -i "$env:TEMP/Listen.s16" "$env:TEMP/Listen.wav"
```

| 구간 | 확인할 소리 |
|---|---|
| 0~2초 | 돌 통로를 걷는 민우와 벽 반사음 |
| 2~5초 | 왼쪽에서 오른쪽으로 바뀌는 상대의 모래 발소리 |
| 5~7초 | 일반 방어 다음 받아치기 |
| 7~9초 | 타격과 호흡 |

Close.fol의 SHA-256은 `e66469aeef151ce1aefa2e28301ec4988fc4d99104287868ace0ce184887f8f5`입니다. 로더가 참조하는 바이트 배열은 재생 중 유지합니다. 48 kHz 두 채널 16비트이며 한 프레임당 4바이트입니다. 60 Hz 검수 때 한 번에 800프레임을 기록합니다. Listen.cpp의 Scene이 두 전투원의 발, 검, 충돌, 방어와 접촉 속도를 전달하는 예시입니다.
