# CP03-E-DINER · 엔딩 식사 배우와 손·입 접점

[#35 담당 E](https://github.com/SKYRPG8957/BBAEBIUS/issues/35) · [CP03 기준](https://github.com/SKYRPG8957/BBAEBIUS/commit/47570963b30c24857e96e66c627711c55bd570b336a55fb8c8345762c4145ade) · 실기 검토 대기

## 선택한 배우와 사용 범위

- [팀 CAST 기록](../CAST.md), [StageCast](../../Scripts/StageCast.py)와 [배정자의 사용 범위](https://github.com/SKYRPG8957/BBAEBIUS/issues/35#issuecomment-7848219774)를 확인했다. 팀이 보유한 빼르세르크 Headland의 Littoral41 `SK_Minwoo` 성인 전신 한 벌, Portrait24 `A_Minwoo_idle`, 내장 얼굴·머리카드·손 모프를 사용한다. 제작 주체는 팀의 기존 Headland 제작진이다. 별도 개인 저작자 명단이나 외부 공개 라이선스는 확인되지 않았다. 승인된 이 프로젝트 내부에 한정하고 원본이나 개인 얼굴·캡처를 공개 재배포하지 않는다. A가 기존 156개 자료의 해시와 로컬 사용 권한을 확인한다. 외부 모델, 모션, 추가 다운로드 비용은 없다.
- 기존 동작 목록에는 식사 전용 클립이 없다. 대기 0.42초의 관절 상태를 한 번 읽고 같은 65본 계층에서 앉은 다리, 발, 팔꿈치, 양손, 척추, 목, 머리를 다시 맞춘다. `hand_r` 기준은 [인장과 같은 손바닥](../../Source/BBAEBIUS/CourtPerformance.h)이다. [Epic의 Two Bone IK](https://dev.epicgames.com/documentation/en-us/unreal-engine/animation-blueprint-two-bone-ik-in-unreal-engine)처럼 관절의 굽힘 방향과 목표를 분리한다. [UPoseableMeshComponent](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/UPoseableMeshComponent) 한 개를 세트에 종속시키고 프레임 누적 없이 양쪽 링크 길이를 보존한다. 전투 배우와 물리 상태는 그대로 둔다.
- Weave·Shorts·Sash에 M_ClothShade를 재사용한다. [CourtDress](../../Source/BBAEBIUS/CourtDress.h)의 속옷 패턴을 좌식 길이로 줄이고 [RoyalCloth](../../Source/BBAEBIUS/RoyalCloth.h)의 양쪽 소매를 팔꿈치·손목에 맞췄다. 몸과 얼굴은 원래 재질을 유지한다. 기존 팀 팩 기준 추가 원본 크기는 0바이트다. 움직이는 절차 메시 12,792정점, 손잡이 포함 유골함 8,520정점, 속옷 14,976정점이며 원본 캐릭터 LOD1(최상위 설정값 1)의 실제 메모리·GPU 비용은 패키지에서 측정해야 한다.
- 장면은 기존 대역 그리기를 호출하지 않는다. 전신 리그 누락 시 세트와 자막을 보존하고 경고를 남긴다. 대기 클립만 누락되면 기준 자세로 시작한다. 명시된 관절, 얼굴 모프, 재질 또는 어울리는 얼굴 차이가 부족하면 승인 보류다. 같은 모델을 사용하므로 민우와 식사 인물의 구분도 확인한다.

## 손·입·카메라

민우의 유골함을 `hand_r`의 인장 그립에 고정하고 44분할 곡면과 별도 손잡이를 사용했다. 재는 부리에서 출발해 기존 낙하 경로에 합류한다. 9.56초에 죽 표면에 닿고, 9.65초에 뜨고, 10.81~11.15초에 숟가락 앞쪽이 입에 닿는다. 오른손 소켓 실측 위치로 숟가락을 옮겨 팔 길이가 부족할 때 입 쪽의 오차를 그대로 기록한다. `Mouth` 소켓이 없으면 머리 기준 11.25 cm 전방, 1.55 cm 아래에서 턱 모프만큼 내린다. 이 오프셋과 목뼈의 삼킴 움직임은 추정치다. 독립된 목젖 뼈와 손가락별 모션은 확인되지 않았다. 복부 소리에 왼손·시선·옷이 반응한다. 17.45초 트림 뒤에 가슴이 가라앉는다.

30·60·120 Hz의 정상과 0.25배, 정방향·역방향에서 기준 골격의 그립과 입 가장자리 오차는 0.001 mm 미만이었다. 동일 시험 골격에서 과거 Plea 머리 상단의 정규화 여유가 −0.460이었다. 수정본에서 16:9·21:9·2560×1080의 머리·입·그립·숟가락·배 표본은 최소 0.270이 남았다. 화면 중심에서 가장자리까지 거리를 1로 둔다. 별도 로컬 모의 계층에서도 10,320회 갱신 후 배우 해제와 발·손을 검사했다. 실제 골격과 옷 관통 판정은 아래 실기에서 한다.

## A와 B에게 요청하는 실기

```powershell
.\BBAEBIUS.exe -ArenaNoonCheck -RenderOffscreen -windowed -ForceRes -ResX=1920 -ResY=1080 -NoSplash -unattended -log
.\BBAEBIUS.exe -ArenaNoonCheck -RenderOffscreen -windowed -ForceRes -ResX=2520 -ResY=1080 -NoSplash -unattended -log
python -B Tests/noon_a_ed.py <실행별-폴더>
```

Development에서 기본·성능 우선별 새 폴더에 로그 Run.log와 PNG 7개를 보관한다. CP03의 N365 Ending, N412 Supper, N453 Plea, N488 closed=1과 `E_DINER`의 mouth_socket, grip_mm, lip_mm를 본다. 여기서 grip_mm는 손과 목표의 차이이며 실제 숟가락은 손을 따라간다. 점프가 있는 이 검사는 중간 컷 전체를 포함하지 않는다.

18전 정상 우승 후 엔딩 시작을 0으로 두고 60fps 원본에서 115~211(기울기와 유출), 552(뜨기 직전), 579(뜨기), 649~669(입), 679(삼킴), 789~1023(배 대사), 1047~1090(트림), 1116(숨), 1254(마무리)를 정상·0.25배·역재생·정지로 확인한다. 손과 손잡이·소매 관통, 음식/금속 잔상, 목 경계와 턱, 과노출, 눈·머리카락·자막 잘림과 음향 시차를 확인한다. 무음도 반복한다. 각 지점에서 Esc와 복귀, Enter 스킵 뒤 배우·유골함·효과음 잔존 0건, 결과창에서 새 Enter로 무한 전환 1회를 확인한다. 캡처는 팀 전용으로만 보관한다.

## 재현과 검사 범위

```sh
mkdir -p Saved
c++ -std=c++17 -Wall -Wextra -Werror -O2 -UNDEBUG Tests/cp03_e_diner.cpp -o Saved/test-cp03_e_diner
Saved/test-cp03_e_diner
```

Windows x64 Clang C++17에서 위 검사를 실행했다. 고정 CP03 원본의 구형 관중석 검사에서 `gallerySeatAngle`을 찾지 못한다. 별도 사본에 [A-CP4](https://github.com/SKYRPG8957/BBAEBIUS/commit/da957cffad55ae5abc9f70e9c8762a48f1e100f9737a91d34405becd583ed09b)의 `Tests/noon_a_cp4.cpp`와 `Tests/stand_silhouette.cpp` 두 파일만 대입하고 `bash Scripts/test.sh`로 C++ 126종, Python 5건 통과를 확인했다. 그 두 파일은 제출에 포함하지 않았다. UE 5.9 빌드·PIE·패키지 실기 검토 대기.
