# 전장 음향

근접 효과음 34개를 48 kHz 16비트 PCM으로 변환했습니다. 발소리는 지면과 왼발·오른발에 따라 달라지며 상대와의 거리와 플레이어의 시선에 따라 지연, 좌우 레벨과 고역을 조절합니다. 관중 함성과 날씨의 배경음에는 기존 합성음이 남아 있습니다. 이 파일은 헤드폰용 HRTF 처리나 전장 전체의 음향 시뮬레이션을 보증하지 않습니다.

## 원녹음

- [Fantozzi's Footsteps](https://opengameart.org/content/fantozzis-footsteps-grasssand-stone) · Fantozzi의 돌바닥과 모래 발소리 12개
- [RPG Audio](https://kenney.nl/assets/rpg-audio) · Kenney Vleugels의 천, 가죽, 칼, 금속과 문 효과음 19개
- [Breathing Tired](https://opengameart.org/content/breathing-tired) · mikeask의 호흡을 나눈 세 구간

원녹음은 [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/)으로 배포된 자료입니다. 효과음은 자르기, 대역 제한, 속도 변경과 레이어링을 거쳤습니다. 이 버전은 금속 용기 3개를 kibibu의 [Sword Dings](https://freesound.org/people/kibibu/packs/1383/) 중 [1](https://freesound.org/people/kibibu/sounds/22425/), [2](https://freesound.org/people/kibibu/sounds/22426/), [3](https://freesound.org/people/kibibu/sounds/22427/)의 48 kHz 공개 미리듣기 음원으로 교체했습니다. 검에 금속 손잡이를 부딪힌 녹음으로 날이 울리는 층을 만듭니다. 나머지 Kenney 음원은 16개입니다. 민우 역 배우의 실제 목소리 녹음은 포함하지 않았습니다.

## 다른 PC에서 듣기

이 폴더에서 C++17 컴파일러와 FFmpeg로 9초짜리 비교용 클립을 만듭니다. 이 테스트는 실제 게임의 믹서에 정해진 순서로 이벤트를 보냅니다. 이 브랜치는 전장 코드의 소리 출력을 자동으로 교체하지 않습니다.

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

Close.fol의 SHA-256은 `b3903b005cc874691c19b1b864072289dc7bf777d529df49ae079b4596f77dbd`입니다. 로더가 참조하는 바이트 배열은 재생 중 유지합니다. 48 kHz 두 채널 16비트이며 한 프레임당 4바이트입니다. 60 Hz 검수 때 한 번에 800프레임을 기록합니다. Listen.cpp의 Scene이 두 전투원의 발, 검, 충돌, 방어와 접촉 속도를 전달하는 예시입니다.
