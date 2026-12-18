# CP03-E-LODGING · 숙박 시선과 거래 종료, 실제 입력 1,136프레임

[#40 두 번째 항목](https://github.com/SKYRPG8957/BBAEBIUS/issues/40) · [B의 실제 입력](https://github.com/SKYRPG8957/BBAEBIUS/issues/41#issuecomment-7848906690) · [고정 CP03](https://github.com/SKYRPG8957/BBAEBIUS/commit/47570963b30c24857e96e66c627711c55bd570b336a55fb8c8345762c4145ade)

## 적용과 경계

팀이 이미 쓰는 `ArmorerRoom.h`의 침구·들보·문고리 좌표, `Visit`의 입력과 거래 원장, `ArmoryScene.inl`의 시점·조명 인터페이스를 유지한다. [B #36의 양손](https://github.com/SKYRPG8957/BBAEBIUS/issues/36#issuecomment-7849336847)은 B의 경로로 둔다. 외부 자료나 추가 리그·동작·파일 입출력은 없다. CP03 N148이 판매대 전개 상태에서 바로 눕는 경로에도 손·물건·초점이 남지 않게 전환 시 값을 비운다. 실제 취소와 회수 후에는 선택과 거절 메시지도 풀며 잔액·소유권을 보존한다.

- 방에 들어서면 창구, 문, 침구를 짧게 함께 보여 준다. 첫 이동·시선 입력이 있으면 빨리 걷는 시점으로 돌아온다. 플레이어 방향·발 위치·마우스 입력은 바꾸지 않는다.
- 구입한 날에만 E로 눕는다. 0.27초 베개, 0.50초 보료, 1.35초 천장, 새벽 채광창 방향, 눈뜬 뒤 1.03초 문, 1.55초 원래 시점으로 이어진다. 취소하면 같은 길로 돌아온다. 출정은 문고리에 시선을 두고 기존처럼 0.4초 뒤 한 번 일어난다.
- 기존 `V.night()`와 `V.prone()`은 바로 작동한다. A가 조명과 소리의 방향 차이를 더할 때, Store.Frame 뒤 `const auto room=Visit.atmosphere();`에서 `highWindow`는 Clerestory, `exit`는 DoorLight, `hearth`는 각 Lamp의 기본 루멘이다. 기존 작은 불꽃 변화량은 유지한다. 믹서 준비 뒤 입실 분기의 `Mixer.bed.shelter=1` 자리에 `room.shelter`를 넣으면 기존 바깥 소리가 밤에 더 줄고 새벽 창 쪽 빛이 먼저 돌아온다. 일시정지와 음소거는 기존 경로를 유지한다. 공통부와 B의 장면은 이 커밋에서 바꾸지 않았다. 숙박 저장은 기존 버전 1 구조의 메모리 왕복까지만 확인했다.

## 실제 입력으로 재현한 잔액

검사에서는 각 경기의 상대 패배만 유도했다. 이동·방향·구매·장비·잔액·숙박·출정 결과를 주입하지 않았다. 자동 컷의 잔여 상태 재현은 별도의 카메라 검사다.

|경로|입력과 결과|금화|
|---|---|---|
|B 60 Hz 첫 전투|말 걸기, 철퇴 45 부족, 진열 전환·취소, 검 1단계, 휴식 건너뛰기, 출정|100 → 15|
|연속 1전|구매 없이 문으로 이동|100 → 100|
|연속 2전|검 1단계, 눕기 취소 후 정상 수면|208 → 123|
|연속 3전|철퇴 1단계, 눕기 취소 후 아침 건너뛰기|239 → 94|
|연속 4전|검 무료 재장착, Shift+E 2단계, 휴식 전 문 거절, 수면 뒤 5전|218 → 218 → 133|

B 1,136프레임은 60 Hz 원 입력 그대로다. N823 회수 뒤 (−1.558, 0), N915 눕기 (−2.891, 0.786), N965 Enter, N1065 깨어남, N1110 문 (−2.891, 1.982), N1136 2전 진입. 별도 4전은 30·60·120 Hz에서 결제 3회, 출정 4회다. 카메라는 6개 위치, 5개 시선, 정속·¼속에서 각 단계 경계, 취소 역행과 침구·출구 투영을 검사했다. 방의 실제 삼각형을 국소 투영해 베개와 문고리를 확인했다. 누운 자리에서 아침 채광창을 가리는 돌출 창턱은 다음 방 구조 건에서 다룬다.

## UE 5.9 요청

`-ArenaNoonCheck -UseFixedTimeStep -FPS=60 -windowed -ForceRes -ResX=1600 -ResY=900` N132→148→164, 이어 `-ArenaShopTest -UseFixedTimeStep -FPS=60`에 #41의 구매 이후 키를 A가 반영해 확인한다. QA 스크립트를 그대로 쓸 때는 숙박을 생략하므로 위 1,136프레임의 재현과 구분한다. 기본·성능 우선, 1920×1080·2520×1080, 정속과 ¼속에서 입실, 회수, 눕기 시작/취소, 천장·아침, 출정 시선과 키 방향, 손 잔상과 소리 변화를 확인한다. 실제 빛 번짐·시점 어지러움·음향은 실기 검토 대기.

## 재현과 검사 범위

```sh
mkdir -p Saved
c++ -std=c++17 -Wall -Wextra -Werror -O2 -UNDEBUG Tests/cp03_e_lodging.cpp -o Saved/test-cp03_e_lodging
Saved/test-cp03_e_lodging
```

Windows x64 Clang C++17에서 위 검사를 실행했다. 고정 CP03 원본의 구형 관중석 검사에서 `gallerySeatAngle`을 찾지 못한다. 별도 사본에 [A-CP4](https://github.com/SKYRPG8957/BBAEBIUS/commit/da957cffad55ae5abc9f70e9c8762a48f1e100f9737a91d34405becd583ed09b)의 `Tests/noon_a_cp4.cpp`와 `Tests/stand_silhouette.cpp` 두 파일만 대입하고 `bash Scripts/test.sh`로 C++ 126종, Python 5건 통과를 확인했다. 그 두 파일은 제출에 포함하지 않았다. UE 5.9 빌드·PIE·패키지 실기 검토 대기.
