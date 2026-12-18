# A · #50 관중 반응 음향

## 연결

`ArenaMode.cpp`의 일반 include 영역에서 `StandSound.h`를 가져온다. 소리는 CPU에서 기존 48kHz 스테레오 장치 큐로 합산한다. `SoundStage.inl`의 필드 순서와 호출은 다음과 같다.

```cpp
TArray<uint8> StandBank;
Sand::StandSound Stands;

// In LoadTracks(), after checking size and reading Stand.bsc once.
if (!Stands.bind(StandBank.GetData(),StandBank.Num())) StandBank.Empty();

// Immediately after Runtime->Mixer.listen(), using the same metre convention.
Runtime->Stands.listen({float(Eye.X*.01),float(Eye.Y*.01),float(Eye.Z*.01)},
                       {float(Aim.X-Eye.X),float(Aim.Y-Eye.Y),float(Aim.Z-Eye.Z)});

// In SceneSound(), once after SyncTrack() and before the pause return.
Stands.update(Duel,Spectators,Track.space,Paused,Tune.foley);

// In MixVoices(), before Track.mix() so dialogue ducks the stand layer too.
Stands.mix(Stereo,Frames,Muted);
Track.mix(Stereo,Frames,Muted);
```

- 에디터는 프로젝트 Saved 아래, 팀 실행본은 실행 파일 옆에서 `Stand.bsc`를 찾는다. 16바이트 이상, `Sand::StandSound::MaxBytes` 이하일 때만 읽는다. 읽기 오류, 해시·규격 불일치, 파일 누락은 새 레이어만 생략하고 기존 음악, 효과, 대사는 유지한다.
- `bind`는 메모리를 빌린다. 재바인드 또는 객체 파괴 전까지 원본 데이터의 주소와 내용을 유지한다. 재바인드 실패 시 이전 클립을 모두 해제한다. `ready()`와 `activity()`로 시작 횟수, 최근 구간 번호와 동시 재생 수를 확인할 수 있다. 상태 갱신과 합산은 같은 스레드에서만 호출한다. 장면 중 디스크 읽기와 동적 할당은 없다.

## 반응과 균형

- 기존 `Spectacle::next`를 독립 커서로 읽는다. 돌을 던진 자리에서 야유가 먼저 나오고 착지 뒤 주위 좌석이 반응한다. 바닥 충돌음은 `SpectatorSound`에서만 재생한다. 왕이 재촉하면 기존 소리를 짧게 감쇠하고 다음 웅성임을 미룬다.
- 피격 위치를 최근 접촉 기록에서 받아 아군 피해에는 불만, 상대 피해에는 환호가 난다. 패리의 박수, 반격의 가까운 탄성, 연속타의 긴 함성, 승패의 반응이 달라진다. 특수 반응과 일반 피격의 중복을 막고 대결 종료 시 기존 음성을 36ms 동안 줄인다.
- 관중 섹션과 개인을 구분한다. `CrowdAcoustics`의 카메라 기준 좌우, 거리 감쇠, 음속 지연, 반사 경로와 필터를 재사용한다. 큰 관중 무리는 개인보다 멀리 전달된다. 근처에선 강한 목소리와 박수, 중앙에선 여러 좌석의 함성이 우세하다. 무작위 선택은 전투 난수와 별개다. 같은 구간의 즉시 반복과 짧은 시간 중복을 억제한다.
- 장면 정지 때 미도착 소리는 취소한다. 일시정지는 시간을 멈추고 마스터 뮤트, 효과음 0, 장치 없는 검증은 소리 없이 시간을 진행한다. 동시 발음 10개 중 4개는 결과 연출을 위해 확보한다. 타격 직후 잠시 관중을 줄이고 채널마다 남은 음량 여유 안에서만 추가한다.

## 검증

```powershell
zig c++ -std=c++17 -O2 -Wall -Wextra -Werror -UNDEBUG Tests/stand_sound.cpp -o stand_sound.exe
.\stand_sound.exe
.\stand_sound.exe Saved/Stand.bsc Saved/StandFilm/Mix48.pcm Saved/StandReview.wav
```

세 번째 명령은 관중 레이어를 적용하기 전의 `-ArenaStandCheck -ArenaStandFilm` 48kHz 스테레오 원본을 입력으로 사용한다. 같은 녹음을 두 번 얹지 않는다. 60Hz 입력 2,438틱과 영화 창 1,050틱을 재연해 840,000프레임, 17.5초 WAV를 내보낸다. 촬영 구간 사이에는 편집용 8ms 페이드를 넣었다. 관중석, 돌, 근접 결투는 기존 촬영 카메라 좌표다. 일반 플레이 시점은 근사했으며 기존 믹스에 관중을 더하므로 실제 음성 덕킹과 결과가 조금 다를 수 있다.

합성 파일, 실제 변환 파일, 누락·손상, 반대 시점과 회전, 거리·도달 시간, 반복 제한, 뮤트와 일시정지, 효과음 0, 버퍼 분할, 장면 전환, 최대 음량을 독립 검증했다. 실제 입력으로 최대 7개가 동시에 재생됐다. 편집본에서는 2.23초 정체, 3.77초 돌 투척, 4.97초 착지, 13.88초 반격, 15.95초 연속타, 17.15초 승리 순으로 이벤트가 발생한다. 청취 시점에는 거리와 반응 지연이 더해진다. 마지막 승리 직후 0.35초만 담기므로 긴 환호는 게임 안에서 끝까지 확인한다. UE 통합, 실제 장치 큐, 화면과의 최종 동기화는 별도 검수 대상이다.
