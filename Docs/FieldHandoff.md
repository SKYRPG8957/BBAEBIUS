# #14 현장 소스 인계

[통합 담당의 요청](https://github.com/SKYRPG8957/BBAEBIUS/issues/1#issuecomment-7831457335)에 따라 `main@b5ba19e49ff4`에서 `handoff/arena-01-field`를 분리했다. 합본은 통합 담당이 관리하는 `integration/arena-01`이다. 이 브랜치는 현장 기능을 검토하기 위한 코드다. 게임 원본, 생성 에셋, 실행 파일, 작업 배정 도구 변경은 들어 있지 않다.

## 필요한 범위 고르기

| 커밋 | 검토 대상 | 합본에서 확인할 점 |
|---|---|---|
| `1f8d95772b6b` | 관중 모델 변환, 시선, 반응, 근접·관중 믹서 | D2·#20과 각각 한 번만 연결 |
| `af1bff38fcc5` | 기마, 낙상, 회전하는 검의 접촉과 독립 검사 | `Fighter.h`에 공통 타입을 분리했다. `Duel.h` 전체를 덮어쓰면 다른 세션의 판정이 사라진다. |
| `da10915247aa` | UE 애니메이션 프록시, 각운동량, 등자와 기수 접지 | `CastMotion`과 `Stable.inl`을 같은 뼈대에서 확인 |
| `c3e147616556` | 검·방패·기수의 실제 소켓과 외형 의존성 | 캐릭터, 장비, 날씨 파일은 검증에 사용한 참조 구현이다. 통합본과 다른 부분만 대조 |
| `235611f35fac` | `ArenaMode.cpp`의 현장 호출부·검사용 진입점과 관중석 배치 | 합본의 입력·시점·입장·서약·나팔·UI를 유지하고 호출 순서만 비교 |

D2·E1·I2·G2·O1의 공개 헤더와 독립 검사, B1·C2·Q1·Q2·R1·S1·S2·E2의 공개 헤더는 기존 Git 객체를 참조한다. 수정한 공용 헤더는 `D1 ArenaSurface`, `R2 CampaignBelt`, `L1 CombatBreath`, `N2 DuelPacing`, `C1 FacePerformance`, `F2 FallMomentum`, `A2 FrameHistory`, `B2 RecoverySupport`, `H1 SteelContact`, `H2 StormPath`, `N1 VeteranCrawl`이다. C2 검사는 등자 조건을 추가했다. 원래 제출 브랜치에는 변경이 없다.

## 호출 순서와 충돌

1. `Terraces.h`의 `Spectacle::step`이 사건을 프레임당 한 번 받아 22구역과 5층에 전파한다. [D2의 대안](https://github.com/SKYRPG8957/BBAEBIUS/tree/40f5fc46d7df8173f11bec63ac4e7b29f65f7cdeb5ae4cab60357d8655e0ed58)과 이쪽에서 두 번 주입하지 않는다. `FAudience::Build`로 좌석을 만들면 기존 `FGallery`와 `FFrontRow` 생성·갱신을 제외한다. `React(Clock, Spectators, Game)`는 사건을 소비한 뒤 시선과 구역별 강도를 한 번 올린다. `Lookout.inl`의 갱신 대상 수는 화면에 그려진 인원 수와 다르다.
2. [#20의 Close.fol](https://github.com/SKYRPG8957/BBAEBIUS/blob/b24f293/Source/Studio/Foley/README.md)은 `BFO1` 48 kHz 34개 모노 클립이다. SHA-256은 `b3903b005cc874691c19b1b864072289dc7bf777d529df49ae079b4596f77dbd`다. 이 데이터를 `CloseSamples`에 읽거나 개발 사본에 `Content/Field/Close.bin`으로 준비한다. 두 `Sand::CloseFoley` 정의 중 하나만 사용한다. 이 브랜치의 구현은 `StandSound`도 받는다. `Stands.bin`은 `BSA2` 11개 스테레오 클립이다. 두 바이트 배열의 수명은 믹서보다 길어야 한다. 매 게임 틱 `trigger`를 한 번, 출력이 필요할 때만 `render`를 호출한다. 48 kHz, 좌우 16비트, 프레임당 4바이트다. 입장 전환에서 합성 벨과 문 효과음이 난다. 합본의 입장 나팔 이벤트를 따로 중복 호출하지 않는다.
3. `TG_PostPhysics` 시점에서 보이는 등자와 직전 평가를 측정한다. `Steed.Update` → `Hero.Update`에 `Steed.Pose()` 전달 → `Stirrups.Set` 순서를 유지한다. `FTreadPose::Shortening` 11.25 cm와 등자 재질의 `Shortening`을 같이 쓴다. 기수는 65본, 말은 `Spine`, `Chest`, `Front_Upper_R/L`, `Hind_Upper_R/L`을 사용한다. 애니메이션 작업 스레드에는 좌우 발판의 복사본을 넘긴다.
4. `Game.liveContacts`를 켜면 일반 검격은 정해진 시각의 자동 명중을 건너뛴다. 양쪽 무기 소켓 갱신 후 `FEdgeRig::Check` 두 번, 상처 소켓 갱신 후 `FFallingWeapon::Check` 두 번을 선수별로 한 번씩 호출한다. 과거 `FLooseEdge`는 함께 사용하지 않는다. `EdgeRig.inl`이 메시의 cm를 m로 바꾸며 몸통 등 15개 캡슐과 방패 9개 구간에서 첫 접촉을 찾는다. 같은 낙상에서 한 번만 판정한다. 방패를 들고 있는 상태에서도 가려지지 않은 하체가 맞을 수 있다.
5. `Tests/field_tracks.cpp`가 이쪽의 발자국 검사다. #21의 `Tests/footing.cpp`와 구분했다. `CrowdHands`와 `CrowdAcoustics` 독립 검사를 실제 손 리그나 전체 음향 경로의 연결 증거로 간주하지 않는다.

## 로컬 전용 입력과 재생성

`Content/Field` 등 로컬 입력을 Git에 넣지 않는다. 다른 팀원의 변경 사항과 에셋을 보존하려면 새 개발 사본의 출력 경로를 확인한 뒤 필요한 변환만 수행한다. Python 3.11에 NumPy, SciPy, fast-simplification, SoundFile이 필요하다. 입력의 공개 출처와 파일 지문은 `Scripts/People.json`, `CaveaTakes.json`, `CMUTakes.json`, `ArenaRecordings.json`, `Surfaces.json`에서 확인한다.

| 파일 | 내용 및 준비 방법 |
|---|---|
| `Spectators.bin`, `Patrons.bin` | 창작 얼굴 각 6개. 얼굴마다 little-endian uint32 정점·삼각형 수, 정점마다 float32 5개, 삼각형마다 uint32 3개. `CitizenBody.portraits`가 첫 478개 정점을 읽는다. 두 파일은 모션 검사에도 필요하다. |
| `Citizens.bin` | `BCW4`, 체형 12종, LOD 4단계, 동작 6개, 동작당 24표본. `FetchCrowd.py`로 검사한 데이터와 위 창작 얼굴로 `CitizenBake.py`에서 생성한다. 이전 `Crowd.bin` 형식과 호환되지 않는다. |
| `M_Audience`, `CrowdHair` | `ArtSource`의 `Spectators.png`·`Patrons.png`, `CrowdHair`의 머리카락 지도와 `Surfaces/T_Linen_D`·`T_Linen_N`·`T_Linen_ARM`이 필요하다. UE 5.9에서 `BuildColiseum.py` 다음 `BuildCrowd.py`를 실행한다. `Forum.inl`이 포함하는 `Portico.inl`의 `Roman::Tiers`와 `Audience.inl`을 함께 유지한다. 3개 구조층의 12·14·16열을 5개 관람 구역으로 분류한다. |
| `Movement.bin` | `BMC1`, 18개 관절의 보정 동작. `Retarget.py`로 생성한다. 기본 민우 메시, 애니메이션, 머리카락과 말 리그는 권한이 있는 로컬 개발 자료에서 준비한다. |
| `M_WetStirrup`, `M_Manica` 등 | UE에서 `BuildTack.py`와 `BuildArmory.py`를 사용한다. 생성 재질과 캐릭터·군마 파일은 코드 검토본에 포함되지 않는다. `Heads.bin`·`Coat.bin`·`Mane.bin`과 기존 생성 자료를 보존한다. |

예시는 저장소 루트에서 실행한다. `../field-data`는 저장소 밖 캐시다. 기존 캐시만 검증할 때는 `--download`를 생략한다. 모델과 음원은 아래의 독립 C++ 기본 검사에 필요하지 않다.

```sh
python -B Scripts/FetchCrowd.py ../field-data --download
python -B Tests/citizen_motion.py ../field-data/crowd
python -B Scripts/CitizenBake.py ../field-data/crowd
python -B Scripts/Retarget.py ../field-data/cmu --download
python -B Scripts/ArenaRecordings.py ../field-data/arena-audio --download
```

## 독립 검사 및 판정 기준

```sh
set -eu
mkdir -p Saved
for unit in terraces crowd_wave spectator_focus audience_wardrobe crowd_hands crowd_acoustics soundstage rider_balance seat loose_horse contact falling_blade ground_fight field_tracks duel campaign field stress; do
  c++ -std=c++17 -Wall -Wextra -Werror -O2 "Tests/$unit.cpp" -o "Saved/field-$unit"
  "./Saved/field-$unit"
done
```

- 기본 C++ 18종을 통과했다. `ground_fight`의 포복 역전은 상대의 시작 체력을 0.5로 설정한 제한 시험이다. `falling_blade`는 30·60·120 Hz에서 9.276 m/s, 프레임 내 접촉 비율 0.873, 방패 우선, 낙상당 1회 판정을 확인했다. 기마 240m는 각각 15.0000·15.0167·15.0083초였다.
- 얼굴 파일 준비 후 관중 12종 총 1,728프레임을 검사했다. 박수의 최소 간격은 1.5mm였다. 가까운 좌석의 옷자락 주름과 손 동작 반복은 합본에서 더 확인한다.
- `./Saved/field-soundstage Content/Field/Close.bin Content/Field/Stands.bin Saved/field.pcm`으로 #20 금속음과 이쪽 관중음을 혼합했다. 17초, 48 kHz 스테레오, −21.1 LUFS, 트루 피크 −2.0 dBTP다. 효과음과 입장 나팔 동시 재생은 합본 검증 대상이다.
- 로컬 선행 패키지에서는 `-ArenaSpillStudy -UseFixedTimeStep -FPS=60`로 27회 중 타격 21회, 방패 차단 6회, 발 접촉 1회를 기록했다. `-ArenaFieldStudy`는 기마 발판·관중 시점, `-ArenaBladeStudy`와 `-ArenaImpactStudy`는 무기와 물리 상태를 기록한다. 정확한 옵션은 각 검사 파일 첫 줄의 명령행 키로 확인한다. 개인 시험본 수치와 합본 수치는 따로 기록한다.
- `BUFFER_READY`는 엔진이 화면 버퍼를 준비한 시점까지의 표본이다. 물리 입력부터 모니터에 보일 때까지의 시간 및 GPU 단독 소요 시간은 별도 측정이 필요하다.

## 자료 출처

- [MPFB](https://github.com/makehumancommunity/mpfb2) 및 [MakeHuman 시스템 에셋](https://static.makehumancommunity.org/assets/assetpacks.html)의 제작 자료를 바탕으로 체형과 의복을 구성했다. [CMU 모션 캡처](http://mocap.cs.cmu.edu/)의 [BVH 변환 자료](https://github.com/Shriinivas/cmubvh)와 [Choreo2](https://zenodo.org/records/29551)에서 관절 운동을 추출해 리타기팅했다. CMU 자료의 출처는 Carnegie Mellon University Graphics Lab Motion Capture Database이며 NSF EIA-0196217의 지원을 받았다.
- [IPqM-Fall](https://doi.org/10.5281/zenodo.12760391)의 다부위 센서 신호를 보정해 지지 동작과 포복 주기로 집계했다. 저자와 기존 변환은 [피해 자료](IMPACT.md)에 기록했다. Tresor Koffi의 [3D skeletons UP-Fall Dataset](https://doi.org/10.5281/zenodo.12773013)에서는 5명, 49개 CSV, 35회 측정의 상대적인 자세 계수를 집계했다. 두 자료의 라이선스는 [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)이다. 변환된 값은 게임 동작에만 쓴다.
- 관중과 발굽 등 녹음의 제작자·원본·변환 입력은 [음원 목록](../Scripts/ArenaRecordings.json), 금속음 출처는 [#20의 안내](https://github.com/SKYRPG8957/BBAEBIUS/blob/b24f293/Source/Studio/Foley/README.md)를 참조한다. 환경의 스캔 재질은 [Poly Haven](https://polyhaven.com/license)의 CC0 자료를 사용한다.
