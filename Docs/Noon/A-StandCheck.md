# A · #50 UE 관중·왕 재촉 인게임 검사

CP03와 A-StandStones, A-Stand, A-StandView를 적용하고 총괄의 자막·믹서 연결이 준비된 뒤 사용한다. 이 검사기는 관중 이벤트, 패리 수, 유효타 횟수와 꽃 수를 직접 만들지 않는다. 기존 Verify 경로에서 실제 Guard, Light, Heavy 입력과 Game::tick, Game::strike가 반응을 발생시킨다. 일반 실조작의 C09a 소켓 검사는 별도 `-ArenaDirectionTest`에서 수행한다.

## 총괄 연결

1. `FArenaRuntime`의 비 Shipping 블록에서 `bool Verify` 직전에 `#include "StandCheck.inl"`을 넣는다. 기존 Verify 조건 맨 앞에 `StandCheck||`를 더하고 자동 입력 분기에서 `Keys=StandCheck?StandKeys():ShopTest?...;`처럼 우선 호출한다.
2. `Audio`의 비 Shipping 블록에서 기존 `const bool ImpactMovie` 직전에 `if(StandMix())return;`을 둔다. TeamCheck.inl의 `ProofAudio`, `SaveProofAudio`와 총괄의 `MixVoices(ProbePCM,N)`을 사용한다. Mixer.render를 마친 바로 다음에 같은 버퍼와 프레임 수로 음성을 합친다.
3. Tick의 비 Shipping 카메라 구간에서 ImpactView 옆에 아래 호출을 넣는다. `KingSpeaking()`은 실제 자막이 표시되는 상태를 반환해야 한다. DrawHUD를 숨기는 조건에 이 검사를 추가하면 자막을 눈으로 볼 수 없다.

```cpp
if(Runtime->StandCheck){
    Runtime->StandView(Eye,Aim,Lens,Post);
    Runtime->StandObserve(Runtime->KingSpeaking(),Runtime->CrowdStones.Rendered);
}
```

## 재현과 결과

Development 실행 파일에 `-ArenaStandCheck -RenderOffscreen -unattended -nosound -NoSplash -ResX=1920 -ResY=1080 -log`를 붙인다. 에디터는 `UnrealEditor.exe BBAEBIUS.uproject -game` 다음에 같은 옵션을 사용한다. 기본은 `Saved/StandCheck/`에 번호가 있는 개별 PNG 32장이다. 장면별 눈으로 확인할 항목은 아래와 같다.

|게임 프레임|장면|반려 기준|
|---|---|---|
|1~90|성문 안 정상 시점|교전 전 야유, 왕 대사 또는 돌|
|91~483|반경 114m 접근|구조물이 보이지 않거나 플레이 시야가 강제로 돌아감|
|484~685|가까운 관중 반응|야유와 실제 표정·자세·음성이 어긋남|
|686~909|좌석·담·착지·구름|허공 생성, 벽 뚫기, 구체 대체, 첫 충돌음 중복, 미끄러짐|
|910~1260|왕의 재촉과 돌 정지|자막 누락, 겹침, 잘림 또는 정지 후 떨림|
|1261~2130|중앙 결투와 재촉|중앙까지 오는 돌, 한 대사 반복, 재촉 시점 오류|
|2131~2438|이전 왕 자막 중 재시작, 패리와 반격, 3연속 유효타 및 승리|이전 자막·돌 잔류, 무기와 손 접촉 오류, 꽃 중복 또는 승패 불일치|

고정 시뮬레이션은 초당 60프레임이다. 2,438프레임은 게임 시간 40.63초에 해당한다. `STAND_EVENT`와 `ARENA_STAND_END failures=0`을 확인한다. 일반 실행과 섞지 않도록 새 실행 로그를 쓴다. 패리 1, 공격 4, 유효 반격 1, 연속타 1, 승리 1이며 꽃 예산은 23+12+76이다.

## 별도 영상 모드

같은 옵션에 `-ArenaStandFilm`을 추가하면 개별 PNG 검사를 대신해 9개 구간을 `Saved/StandFilm/`에 기록한다. 각 구간은 짝수 프레임에서 시작해 끝 프레임 직전까지 2프레임마다 한 장씩 가져온다. 긴 대기 장면을 제외한 1,050게임 프레임을 30fps 525장으로 만든다. 스테레오 48kHz, 채널당 signed 16비트 little-endian을 게임 프레임마다 800쌍씩 렌더하고 같은 구간의 음성만 저장한다. 총 840,000쌍, 3,360,000바이트, 17.5초다. PNG 파일 수, PCM 길이, 로그의 samples를 확인한 뒤 로컬에서 다음처럼 인코딩한다.

```sh
ffmpeg -framerate 30 -start_number 0 -i Saved/StandFilm/%04d.png -f s16le -ar 48000 -ac 2 -i Saved/StandFilm/Mix48.pcm -frames:v 525 -c:v libx264 -crf 16 -pix_fmt yuv420p -c:a aac -b:a 192k -shortest Saved/StandCheck.mp4
```

`Tests/noon_a_stand_check.cpp`는 실제 CP03 경기와 기둥 배치에서 두 타임라인을 재생한다. 자막 표시, 렌더 개수, PCM 길이는 모의 값이다. 이 검사만으로 물리 표현, 그래픽, 자막, 음성을 승인할 수 없다. UE 실행과 프레임·음향의 최종 판정은 총괄이 수행한다. 캡처와 음성은 로컬 검수 자료로 유지한다.
