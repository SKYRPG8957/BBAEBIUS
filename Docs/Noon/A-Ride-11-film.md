# A 기마 11-film · 14초 재현 영상 및 음향 검수

CP04 통합 작업본을 기준으로 한다.

기존 `-ArenaRideCheck` 시나리오를 재사용한다. `-ArenaRideFilm -nosound`는 실제 프레임당 한 번 1/60초를 계산하고 홀수 틱에 30fps PNG 한 장씩 저장한다. 짝수 틱에 걸리는 핵심 16장은 별도 보관한다. 장면 시작은 1, 121, 283, 721틱이다. 각각 보행 접촉, 돌진, 말의 세 번째 피격과 낙마 후 보행 전투, 비주시 5대5 전투를 재현한다. 중간에 장면을 다시 세팅하는 4개 구간이다. `-ArenaRideDetail`을 함께 쓰면 낙마와 비주시 전투에서 사선으로 손과 방패를 가까이 본다. `-ArenaRidePOV`가 우선한다.

## 독립 검사

`Tests/lead_ride_check.cpp`를 C++17, 최적화 O2, 단언 활성으로 실행한다. 840틱에서 영상 420장, 핵심 29지점과 추가 16장, 오디오 672,000 프레임, 카메라 하강 연속성을 확인했다. 기존 기마 피격·보행 복귀·비주시 타격 검사도 통과했다.

## 통합과 검수

`FArenaRuntime::Audio`의 `Transition=false` 직후 개발용 분기에서 `if(RideFilm){RideMix();return;}`을 추가한다. `Mixer.render` 직후 기존 `MixVoices`를 통과하며 48 kHz 스테레오 s16le 2,688,000바이트를 기록한다. 녹음 신호가 0이면 실패한다. 해당 세션의 `Saved/RideCheck/<GUID>`에서 `RideMarkers.csv`의 tick은 1부터, video_index와 audio_sample은 0부터 센다. video_index=-1은 30fps 사이의 틱이다. extra_png=1은 `RideNNNN.png`로 보존한다. `ffmpeg -framerate 30 -i "%05d.png" -f s16le -ar 48000 -ac 2 -i RideStereo.pcm -c:v libx264 -pix_fmt yuv420p -c:a aac -shortest Ride.mp4`로 해당 폴더에서 합친다. 카메라 전환, 급정지, 돌진 후 발과 방패의 지면 겹침, 공격 시 말과 방패 및 검의 실제 거리를 재검수한다. UE 빌드와 실화면 검수는 이 독립 사본에서 수행하지 않았다.
