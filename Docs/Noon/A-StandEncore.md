# A · #50 승리 후 꽃과 화관 촬영

## 두 가지 길이

기존 `-ArenaStandCheck`는 스틸 32장, 여기에 `-ArenaStandFilm`을 더하면 30fps 525장과 840,000프레임의 스테레오 음원이다. 기존 출력 경로와 종료 기준을 유지한다.

- `-ArenaStandEncore`는 Development 긴 검사를 켜고 `Saved/StandEncore`에 40장을 저장한다.
- `-ArenaStandEncore -ArenaStandFilm`은 `Saved/StandEncoreFilm`에 `0000.png`~`0580.png`와 `Mix48.pcm`을 저장한다. 30fps로 19.3667초, 스테레오 48kHz signed 16bit little endian 929,600프레임이다. 이전 촬영과 섞이지 않도록 실행마다 비어 있는 출력 폴더를 사용한다.

```powershell
ffmpeg -framerate 30 -i Saved/StandEncoreFilm/%04d.png -f s16le -ar 48000 -ac 2 -i Saved/StandEncoreFilm/Mix48.pcm -map 0:v -map 1:a -c:v libx264 -preset medium -crf 16 -pix_fmt yuv420p -c:a aac -b:a 192k -movflags +faststart Saved/StandEncore.mp4
```

## 연결과 검증

- `StandEncore`는 `StandCheck`를 자동으로 켠다. 총괄의 장면 전환에서 승리 후 2.37초부터 0.28초간 암전하고 2.65초가 지나면 상점에 입장하게 연결한다. 검사 중 스킵 입력은 보내지 않는다. 상점 진입 전 결제 입력 차단은 실제 게임 입력 쪽에서 담당한다.
- 기존 60Hz 입력, 패리와 반격, 실제 결투로 승리한 2415틱은 같다. 2574틱에서 2.65초 기준을 확인한다. 카메라는 같은 방향에서 열고 꽃이 내려올 때 모래를 따라 낮아진다. 2448은 공중 꽃과 관중, 2480과 2512는 하강, 2556은 암전 전의 발치와 화관, 2566과 2572는 전환을 확인한다.
- `Tests/lead_stand_encore.cpp`와 `Tests/noon_a_stand_check.cpp`를 각각 C++17로 실행한다. 긴 버전에서 보상 1회, 입장 전 구매 없음, 기존 장부 복제본에서 중복 지급·구매·퇴장 차단과 무구매 출구를 확인한다. 자동 촬영은 승리·구매 상태를 직접 쓰지 않는다.
- 독립 실행에서 1600×900 기준 2448의 발은 y=808이었다. 2556에는 최근 투척한 13개가 아래쪽 모래에 투영되고 그중 두 개가 화관이었다. 이는 좌표 검사다. 그림자, 군중과의 겹침, 실제 꽃잎 가독성, 전환과 음향은 UE에서 별도로 확인한다.
