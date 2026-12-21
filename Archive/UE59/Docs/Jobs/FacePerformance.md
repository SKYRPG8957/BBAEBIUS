# C1 · 검투사 시선과 표정

민우와 상대에게 각각 `Sand::FacePerformance` 하나를 둔다. 민우는 0, 상대는 1~5로 생성한다. 라운드 시작 시 `reset(character)`으로 위상과 사망 잠금을 초기화한다.

## 연결

- `Performer.inl`의 `FPerformer::Update`에서 관중 조기 반환 뒤 기존 Blink와 Grit 계산을 교체한다. `update(Dt, input)`은 초 단위 시간을 받아 `FacePose`를 반환한다. 지연 시 최대 50ms를 6단계 이내로 나눠 진행한다.
- `lookRight/Up`은 머리 기준 상대 방향을 눈의 가동 범위로 나눈 값(−1~1)이다. `effort`는 피로, `airHunger`는 호흡 곤란, `cold`는 추위, `windup/parry`는 이미 드러난 공격 준비와 받아치기 강도다. 모두 0~1로 전달하고 피격한 프레임에만 `impact`를 준다.
- `blinkL/R, jawOpen, cheek, crease, nose`를 각각 BlinkL/R, JawOpen, ActCheek, ActCrease, ActNose에 적용한다. 눈동자 채널이 있는 리그에만 `pupilRight/Up`을 연결한다. 눈꺼풀이 85% 닫히면 두 변위와 `pupilVisibility`가 모두 0이다. 기존 메시의 실제 눈동자 채널과 관통 여부는 에디터에서 확인한다.
- `FaceState::Unconscious`는 눈을 감고 힘을 빼며 Awake로 회복할 수 있다. 사망이 확정되면 Dead를 한 번 전달해 현재 표정을 고정한다. HP만으로 사망을 가정하지 않는다. 분리된 머리와 물리 전환된 본에는 적용하지 않는다.

## 검사

저장소 루트에서 `c++ -std=c++17 -O2 -Wall -Wextra -Werror Tests/face_performance.cpp -o Saved/face_performance` 후 실행한다. 30·60·120Hz에서 여섯 위상, 깜박임 차폐, 공격 준비와 받아치기, 호흡 곤란·추위, 피격과 회복, 긴 프레임, 무의식·사망·재시작을 검사한다. 독립 C++17과 UBSan 검사를 통과했다. 공통 호출부와 에셋은 변경하지 않았다. UE 5.9 빌드와 PIE는 미검증이다.
