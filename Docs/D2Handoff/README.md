# D2 관중 반응 인계

이 자료는 통합 담당자가 호출부를 대조하기 위한 소스다. 제출은 [132d52c8e9da](https://github.com/SKYRPG8957/BBAEBIUS/commit/132d52c8e9dadc3b382cbb75ea002fe34d50dc0fac291f6faf4e1bc3d5ad6e05)에서 끝났고 상태는 `review`다. 중간 점검본의 기준은 팀장이 확정하는 `integration/arena-01`의 커밋이다.

## 관중 반응

[40f5fc46d7df](https://github.com/SKYRPG8957/BBAEBIUS/commit/40f5fc46d7df8173f11bec63ac4e7b29f65f7cdeb5ae4cab60357d8655e0ed58)에서 기존 관중석에 22구역 × 5단 반응을 적용했다. 원래 D2 커밋과 비교하면 문서, 스크립트, 코드, 테스트를 합쳐 11개 파일을 변경했다. 공통 합본에서는 기존 카메라·입장·음향 흐름을 유지하고 다음 연결점만 대조한다.

- `Terraces.h`의 `Spectacle::step`에서 경기 상태를 한 번 읽는다. 관중은 전투 난수를 소비하지 않는다. 타격·받아치기·번개는 국소 반응이고 승패는 전체 반응이다. 타이틀 복귀와 새 경기에서 초기화한다.
- `ArenaMode.cpp`에서 기존 `Spectators.cast` 호출을 `applaud`로 교체한다. 경기 갱신 직후 `Spectators.step`을 한 번 호출한다. 그 결과를 관중, 앞줄, 꽃과 음향에 함께 사용한다. `activeFlowers`가 0으로 돌아왔을 때 3번 섹션을 비운다. 일시정지 중에는 진행 시간을 더하지 않는다.
- `FrontRow.inl`은 음수 좌석의 각도를 순환시키고 `Gallery.inl`은 구역별 인스턴스의 현재·직전 반응을 재질로 보낸다. `Scripts/BuildGallery.py`에서 생성하는 `M_GalleryWave`가 필요하다. #14에서 갤러리를 교체한다면 같은 관중석을 두 번 생성하지 않는다.
- P2의 `Tests/match_timeline.cpp`에서 관중 계산에 20ms씩 4회만 주면 첫 도착인 100ms 전에 실험이 끝난다. 동일 타격을 한 번만 전달하고 다음 타격까지 0.5초를 진행한 별도 검사에서 사건 6종이 기록됐다. P2 파일은 D2 인계 대상에서 제외했다.

### 재검증

```sh
bash Scripts/test.sh
```

Zig 0.14.1의 C++17 모드에서 단언을 켜고 실행해 총 6종이 통과했다. 30·60·120Hz에서 각 110칸에 도착했다. 활성 꽃 수의 최댓값은 맑음 77, 비 50, 눈 38이다. 21↔0 경계, 연속 사건과 제목 화면·새 경기 초기화도 검사했다.

UE 5.9.0 Win64 Development의 Game과 Editor 모듈을 같은 소스 트리에서 빌드했다. D2 전용 검증 장면에서 네이티브 렌더링도 확인했다. 공통 점검본의 관중·소리와 프레임 비용은 팀장이 고정한 SHA에서 따로 검증한다.

## 통합 담당자 참고

바로 실행되는 범위는 위 커밋과 같다. 이 폴더의 패치 6개는 기존 실험을 경로별로 나눠 보관한 소스다. 프로젝트 코드가 자동으로 읽지 않는다. 각 패치의 기준은 모두 `40f5fc46d7df`다. 경로는 총 49개이며 서로 중복되지 않는다. 합본에 적용하기 전에 기능별로 대조한다.

- [#14의 현장 세션](https://github.com/SKYRPG8957/BBAEBIUS/blob/65c4e8b4ac6c76cf0ea1f886ad6a3a051e591d3b9251dacd62f2e5cc3f0c797d/Docs/FieldHandoff.md)은 `Citizens.bin`의 BCW4와 `FAudience`를 사용한다. 이 문서의 추가 관중 실험은 BCW2로부터 D2V3을 생성하고 `FD2Theatre`를 쓴다. 입력 형식은 호환되지 않는다. 양쪽 모두 22×5 반응을 읽을 수 있다. `Spectacle::step`과 실제 관중 배치는 각각 한 곳에서만 실행한다.
- #14의 `EdgeRig`와 이쪽 무기·자세 갱신, #12의 새 모션과 이쪽 IK 보정을 함께 쓸 때 소켓과 접촉을 이중 처리하지 않도록 대조한다. 서약과 입장, 조작권 전환, 근접 음향은 합본의 해당 담당자 경로를 우선한다.
- 패치 원문은 각 파일의 링크에서 확인할 수 있다. 팀의 합본과 분리한 깨끗한 인계 사본의 프로젝트 루트에서 다음 두 명령으로 범위와 적용 가능 여부를 검사한다. 두 명령은 프로젝트 파일을 변경하지 않는다.

```sh
git diff --stat 132d52c8e9da 40f5fc46d7df
git apply --check --index --whitespace=error Docs/D2Handoff/01-contacts.patch Docs/D2Handoff/02-cloth.patch Docs/D2Handoff/03-suits.patch Docs/D2Handoff/04-scene.patch Docs/D2Handoff/05-gear.patch Docs/D2Handoff/06-host.patch
```

## 별도 실험의 적용 한계

아래 변경은 로컬 실험에서 추린 소스와 검사의 차이다. Studio 원본, 외부 모델·텍스처, 파생 바이너리, 엔진과 실행 파일은 포함하지 않는다. 자료를 이용할 권한이 있는 팀원이 각자의 로컬 사본에서 생성해야 한다.

| 묶음 | 내용 | 적용 조건 |
| --- | --- | --- |
| [01 contacts](01-contacts.patch) | `Game::resolveContacts`, `Tests/contacts.cpp`, 테스트 실행 목록 | 전투 두 명, 정지한 말과 외곽 경계의 수평 겹침 해소. 거리와 승패에 영향을 주므로 독립 검토 |
| [02 cloth](02-cloth.patch) | `FD2Theatre`, 별도 뷰어, 관중 베이크·검증, 재질 | 06의 모듈 의존성과 `BuildD2Forum` 연결이 필요하다. 1단계의 갤러리와 동시 사용하지 않는다 |
| [03 suits](03-suits.patch) | Blender 장비 제작, `UD2Atelier`, 의상·방패 임포트 | 06의 빌드 의존성이 필요하다. 데이터 경로와 리그는 아래 설명을 따른다 |
| [04 scene](04-scene.patch) | 관람석 기둥과 차양, 바닥 재질과 날씨 | #13의 구조와 겹칠 수 있다. 장면별 선택 적용 |
| [05 gear](05-gear.patch) | 원본 체형 보존, 무기 부착·IK, 낙상 충돌과 물리 설정 | #12 및 #14 담당의 최신 자세와 접촉 구현을 먼저 대조한다 |
| [06 host](06-host.patch) | UE 모듈 의존성, 게임 진입부, 에셋 검사, 패키징·검증 호출부 | 원본 연동 예제다. 전체 시험판의 모든 코드를 함께 쓸 때만 그대로 적용한다 |

### 관중 모델

1. [Studio 제작 자료](https://github.com/SKYRPG8957/BBAEBIUS/blob/codex/neon-production/Docs/STUDIO.md)의 `Content/Field`에 `Crowd.bin`, `Spectators.bin`, `Patrons.bin`, `Heads.bin`이 필요하다. `Crowd.bin`은 BCW2, 18명, 클립당 24프레임이다.
2. 로컬에서 NumPy가 있는 Python으로 `python -B Scripts/D2CrowdBake.py`, `python -B Scripts/VerifyD2Geometry.py` 순으로 실행한다. `D2Theatre.bin`과 `D2Cast.bin`을 만든다. 눈과 입, 옷에 정점과 가중치를 두고 기존 인물의 얼굴 UV를 사용한다.
3. `D2Surfaces.py`는 로컬 `D2Robes.png` 및 `kloofendal_48d_partly_cloudy_puresky_hdri.hdr`가 필요하다. `D2Materials.py`는 기존 Faces와 리넨 재질을 참조한다. UE 5.9에서 두 스크립트를 순서대로 실행한다. 이 입력을 보유하지 않은 사본에서는 1단계 관중석을 유지한다.
4. 방금 생성한 에셋이 준비된 로컬 사본에서 `/Engine/Maps/Entry?game=/Script/BBAEBIUS.D2ViewMode`와 `-D2Inspect`를 사용한다. 일반 결투에서는 `FD2Theatre::Build`, `UpdateFront`, `React`가 기존 두 관중 컴포넌트를 대체한다.

### 의상과 무기

- 배비우스의 기존 `SK_Minwoo` 체형과 머리, 표정, 손과 하의는 유지한다. `SK_D2Suit2`는 같은 골격의 의상 레이어다. 방패 `SM_D2Aspis`의 원점은 손잡이이며 `hand_l`에 붙인다. 사자 머리는 입체 부조와 로컬 노멀·AO 베이크를 함께 사용한다.
- Blender 5.3에서 프로젝트 루트를 `--` 뒤 첫 인자로 주고 `D2Tailor.py`, `D2Drape.py`의 `-1 save export`, `D2Design.py`의 `Aspis bake save export`를 순서대로 실행한다. `ArtSource/Minwoo/Littoral41/SK_Minwoo.fbx`와 인접한 로컬 작업용 텍스처 폴더가 필요하다. 피팅 참조는 저장용 의상에 포함되지 않는다.
- 상대는 시험 당시 공통 `SK_D2Suit1`을 썼다. 이 버전은 `D2Lorica.py`와 `D2Figure.py`가 읽는 [MPFB](https://github.com/makehumancommunity/mpfb2/blob/master/LICENSE.md)의 CC0 입력이 필요하다. 이 시험판의 `D2Drape.py`에서는 주인공 인자 -1만 지원한다. 0 이상을 지정할 때 호출하는 `D2Rivals.py`는 미완성으로 인계 대상에서 제외했다. 상대별 5개 독립 피팅과 최신 장비의 전체 경기 검증은 중단 시점에 미완료였다.
- UE의 로컬 생성 순서는 `D2Ground.py`, `D2Smith.py`, `D2LoadSteel.py`, `D2SuitImport.py`다. 2~7번을 순회하는 의상 임포터는 1번을 자동 생성하지 않는다. 1번은 기존 로컬 생성물을 사용하거나, 같은 `import_costume` API에서 1번을 명시해 먼저 생성하고 저장한다. `Package.ps1`은 이 과정을 전부 수행하지 않는다.
- 금속·가죽·환경은 [Poly Haven](https://polyhaven.com/license)의 [Rusty Iron 02](https://polyhaven.com/a/rusty_iron_02), [Fabric Leather 02](https://polyhaven.com/a/fabric_leather_02), [Kloofendal](https://polyhaven.com/a/kloofendal_48d_partly_cloudy_puresky) 로컬 입력을 사용했다. 외부 자료는 포함하지 않는다.

### 별도 시험 결과

- 관중 지오메트리 검사에서 18명, 메시 30개, 포즈 96개, 정점 175,789개, 삼각형 284,721개를 확인했다. 양쪽 눈과 네 클립의 눈깜박임, 머리 소켓에 연결하는 여섯 얼굴이 통과했다. 관중석 배치 로그는 7,317명이다. 동시에 그린 인원은 따로 측정해야 한다.
- `-ArenaTour -D2Fitting`을 실행한 UE 에디터 게임 모드에서 주인공 의상 2번과 상대 의상 1번 모두 `rig=1`, 프레임 457에서 `D2_FITTING_END`를 확인했다. 마지막 의상까지 포함한 네이티브 패키지는 검증하지 않았다.
- `Tests/contacts.cpp`가 65,536개 배치에서 허용 오차 초과 0건, 최대 오차 0.00076cm를 기록했다. 이 검사는 수평 접촉 거리만 측정한다. 천과 피부의 모든 삼각형, 무기 회전 중 충돌, 전체 Chaos 시뮬레이션은 보증하지 않는다.
- 확장본 C++ 회귀 7종을 재실행했다. 240m 기마 이동은 30·60·120Hz 순서로 15.0000, 15.0167, 15.0083초였다. 접촉 변경을 켜면 60Hz 스트레스 모드 0 승수는 77회에서 78회로 달라진다. 같은 시드로 관중 표시만 비교할 때는 양쪽의 접촉 코드를 일치시킨다.
