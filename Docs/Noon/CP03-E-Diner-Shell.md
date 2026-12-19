# E · 식사 장면 의상과 피부 가림

## CP06 · #35 어깨선과 두 소매

[재배정](https://github.com/SKYRPG8957/BBAEBIUS/issues/26#issuecomment-7858049059)과 [A의 실기 판정](https://github.com/SKYRPG8957/BBAEBIUS/issues/35#issuecomment-7850796980)에 따른 후속이다. 기준은 [CP06 c38ec0a16670](https://github.com/SKYRPG8957/BBAEBIUS/commit/c38ec0a166707398c0f1479f55b565fa00ed84dc2380535d63a3c3789bebf3df)이다. 이전 기기의 [셸 37376c519612](https://github.com/Leewonho-Willi/BBAEBIUS/commit/37376c519612b2829cbb4ffae0c92074a9b353fd479bd7d5ee351755e1f728b8)과 세 경로가 같은 것을 확인했다. E-Entry와 상점, 머리·대사·공용 카메라는 그대로 두었다.

- 목둘레에서 가슴 쪽으로 먼저 내려오는 몸판에 쇄골과 팔의 당김을 반영했다. 왼손의 받침점과 화면에 그리는 천은 같은 격자를 사용한다.
- 팀 `RoyalCloth`에서 소매 치수를 받아 팔꿈치 안쪽에 천을 모으고 바깥은 팔꿈치를 따라 돌린다. 소매산과 소매 뿌리는 위치·법선·염색을 공유한다. 손목에는 팔을 굽혀도 폭이 일정한 띠를 두었다.
- 수저의 금속 재질과 분리해 팀 `M_ClothShade`를 한 번 바인딩한다. 재질이 없으면 `M_ArenaVertex`를 사용한다. [메트로폴리탄 미술관 소장 튜닉](https://www.metmuseum.org/art/collection/search/447842)의 직조 띠 배치를 참고했다. 외부 모델·텍스처를 추가하지 않았다.
- 식사 장면에서만 화질 설정에 맞춰 대비와 노출을 조정한다. 옷은 기존 동적 컴포넌트의 두 번째 섹션에 들어가며, 장면을 닫을 때 이전 대비를 복구한다.

### UE 5.9 Win64 Development 실기

CP06 팀 데이터의 비공개 사본에서 원본과 수정본을 따로 실행했다. 다음 옵션에 매번 별도 `-UserDir` 경로를 준다. 그림 이름이 같으므로 같은 폴더에 연속 실행하면 앞의 검수 화면을 덮어쓴다.

```text
-ArenaNoonCheck -ArenaDinerProbe -UseFixedTimeStep -FPS=60 -RenderOffscreen -windowed -ForceRes -ResX=1600 -ResY=900 -Unattended -NoSound
```

|출력|기본|성능 우선 `-ArenaFast`|
|---|---|---|
|1600×900|정면, `-ArenaDinerSide`, `-ArenaDinerWide`|정면, `-ArenaDinerSide`|
|1920×1080|정면|정면|
|2520×1080|정면|정면|

동일한 빌드로 위 9회 모두 종료 코드 0, `CP03_END film=1 won=1 actor=1`, `CP03_EXIT film=0 closed=1`이었다. 스크립트는 30 Hz로 장면을 전진시키며 중간 시각을 건너뛴다. `-ArenaDinerWide`는 비출시 빌드에서 양 무릎과 팔을 반대편 3인칭 구도로 확인하는 옵션이다.

1. 10.833초 `CP06DinerBite.png`에서 수저가 입술에 닿고 양 손목이 보인다. 새 캡처는 비출시 빌드에서 두 검사 옵션을 함께 쓸 때 한 번 찍는다. 매 실행 10.833~11.133초 10개 표본이 로그 정밀도에서 `lip_mm=0.00`이었다. 11.233초 `CP02Supper`는 이미 수저를 떼는 동작이며 원본과 같은 8.28 mm다.
2. `CP02Plea`에서 왼손이 배로 옮겨간 뒤에도 가슴·무릎 피부 누출이 보이지 않는다. 양손 LOD0 총 36회 판독에서 회당 493,739개 정점, 비손 외곽 최대 0.189 mm, 손목에서 255 mm 초과 0건이었다. 이 수치는 이상치 검사이며 옷과 모든 피부 삼각형의 연속 충돌 측정은 아니다.
3. 정면에서 수저 쪽 소매산이 세로 띠를 가르던 중간 후보의 결함을 바로잡았다. 반대쪽 어깨 봉제선이 가까이서 약간 각져 보인다. 2520×1080 출력은 원본과 동일하게 좌우 300픽셀씩 검은 여백이 있다. 이 작업에서 공용 화면비는 바꾸지 않았다.

PIE·Shipping·음향, 직접 입력에 의한 건너뛰기와 연속 저속 재생 중 깜빡임, 장면 종료 후 화면 설정의 실측은 별도 확인 대상이다. 이 빌드와 화면은 공개 저장소에 포함하지 않는다.

### 독립 검사

동일한 121개 합성 자세에서 CP06의 같은 지점을 다시 쟀다. 가림 검사는 실제 피부 대신 흉골·양어깨·양무릎을 향한 광선이 먼저 천을 만나는지 본다.

|항목|CP06 원본|수정 후|
|---|---:|---:|
|어깨 옆선과 앞 중심의 최소 높이 차|0 mm|70.13 mm|
|윗가슴 두 단 사이의 최소 낙차|38 mm|68.17 mm|
|소매 인접 단의 손목 방향 최소 진행량|−34.7 mm|7.51 mm|
|정면·측면 190회 최소 가림 여유|55.1 mm|44.32 mm|
|수저·앞손·입술 시야 여유|80.2 mm|80.23 mm|
|한 프레임의 옷 정점 수|16,320|19,032|

수저 시야는 그립과 입술, 손목에서 손바닥까지 80% 지점이 천보다 얼마나 먼저 보이는지 잰 값이다.

왼손바닥 가시 여유 최솟값은 3.36 mm, 왼쪽 손목 최대 각도는 24.50°다. 몸판을 손과 공유해도 독립 계산과 일치했다. 9개 시각에서 다른 자세를 거쳐 돌아온 뒤 위치·법선·색을 대조했다. 30·60·120 Hz, 원속·¼배, 순방향·역방향의 합성 동작 검사에서는 75,636개 표본 중 접촉 2,160개, 입술 오차 최대 0.001 mm 미만, 솥 중심까지 옷자락의 최단 수평거리는 343 mm였다. 옷은 20,000정점 미만이다.

```sh
mkdir -p Saved
for t in cp03_e_diner cp03_e_diner_fit cp03_e_diner_shell noon_e08a; do
    c++ -std=c++17 -Wall -Wextra -Werror -O2 -UNDEBUG "Tests/$t.cpp" -o "Saved/test-$t" && "Saved/test-$t" || exit 1
done
```

네 검사는 모두 통과했다. MinGW GCC 15.1에서 `bash Scripts/test.sh`가 `frame_history`에서 중단되어 나머지도 같은 옵션으로 각각 실행했다. 고유 C++ 296종 중 292종 통과, Python `Tests/join_arena.py` 5종 통과다. 실패 4종은 수정 전 CP06에서도 재현했다.

- `frame_history`·`noon_a_impact_acoustics`는 `-Werror=array-bounds`, `weapon_break_view`는 `-Werror=subobject-linkage`에서 컴파일이 중단됐다. 앞의 둘은 `-fno-inline`, 마지막은 `-Wno-error=subobject-linkage`만 추가했을 때 통과했다.
- `noon_e08` 38행은 이전 자막을 기대한다. [A의 자막 검사](https://github.com/SKYRPG8957/BBAEBIUS/commit/241258f4a92ad194b1ce5ee43f34ff64d9097650f9a5f31d6a447dc59045d611)만 별도로 컴파일해 통과했다. 이 보조 결과들은 292종에 더하지 않았다.

[총괄 중간 후보 69ba610](https://github.com/SKYRPG8957/BBAEBIUS/commit/69ba6108de931e59cd01dd4d97c77eef6a7fe83b1cbe5deba126e5ca023538dd)도 세 경로의 출발점이 같다. 별도 사본에 이 제출의 세 파일만 대입한 뒤 위 네 검사와 `noon_e08`·`noon_e08b`까지 6종을 동일한 엄격 옵션으로 통과했다. 이 조합은 독립 검사까지만 수행했다.

---

## 이전 CP03 기록 · CP03-E-DINER-SHELL · 식사 배우 피부 분리와 근경 회랑·정점 검사

[A의 두 번째 1600×900 반려](https://github.com/SKYRPG8957/BBAEBIUS/issues/35#issuecomment-7850075832) 이후 수정이다. 부모는 [DINER-FIT 2a5210ed189e](https://github.com/Leewonho-Willi/BBAEBIUS/commit/2a5210ed189ef3ddacbfdcb0baf7c800447cc31634160640d66c7120607d910a)이다. A가 이 부모를 이미 적용했다면 이 커밋의 세 경로만 가져오면 된다. 기존 엔딩 시간·대사, 캐릭터 3, 입술 13/14, 목 경계, 오른손 숟가락과 주전자의 손 소켓은 유지한다.

## 배우와 소매

- 팀 내부에서 이미 쓰던 Headland Littoral41 `SK_Minwoo`, Portrait24 `A_Minwoo_idle`의 0.42초, 3번 배역·목·수염, `ClaspR/L`과 `FoldR/L`, `M_SkinShade`를 그대로 쓴다. [처음 조사한 권리와 대체 동작](CP03-E-Diner.md)과 [배역·입술](CP03-E-Diner-Fit.md)을 따른다. 배포물에 필요한 비공개 원본은 A의 기존 승인 범위 안에서만 처리한다. 새 외부 자산이나 애니메이션 파일은 없다.
- 기존 Skin 슬롯을 몸통·양손·다리가 공유한다. 같은 모델을 양손에 한 번씩 두고, 매 프레임 전신 IK를 마친 뒤 각 인스턴스는 해당 손목과 손가락만 그대로 남긴다. 나머지 뼈는 각자 소매 안쪽의 한 점에 0.0001배로 모은다. 손목의 컴포넌트 변환을 되돌려 손가락 길이와 모프를 유지한다. 양쪽 소매를 가로지르는 피부 삼각형이 생기지 않도록 두 인스턴스가 서로 다른 기준점을 쓴다. 목과 얼굴은 압축 전에 별도로 맞춘다.
- 관절로 잡은 어깨·소매·소맷부리, 네크라인부터 종아리까지 이어지는 튜닉을 쓴다. 왼손은 실제로 생성한 옷감의 무릎과 배 지점을 따라가고, 허리띠 위로 들어 옮긴다. 정면 모의 팔에서 최대 24.51°, 손 목표 오차 0.001 mm 미만, 무릎·배 정지 구간의 손바닥 중심까지 광선이 옷보다 최소 4.51 mm 먼저 닿았다. 손가락 끝과 실제 배우 피부의 수치는 A의 캡처를 기다린다.
- `ArmorerRoom.h`의 석재 아치와 항아리 함수를 빌려 카메라가 보던 두 방향을 둘러쌌다. 정적 회랑 27,982삼각형은 한 번만 만들며 국소등 두 개는 그림자를 끈다. 식사 장면의 포즈 컴포넌트 한 개와 정적 지오메트리 추가 비용은 실기 프레임 시간으로 확인해야 한다. 리그·피부·얼굴 로드 실패 시 등록한 컴포넌트를 제거하고 세트·자막을 유지한다.

## 카메라 검사

9.65 / 10.81 / 14.35 / 17.41초의 정면·측면과 16:9·21:9 총 16조합에서 가상 머리 기준으로 화면 좌우 끝까지 광선을 쏘고 삼각형과의 첫 교차를 계산했다. 수평선 이상을 보는 5,180개 중 7 m 이내 배경 도달 수가 기존 0개에서 5,180개가 됐다. 가장 먼 지점은 5.49 m, 16조합 모두 아치의 중앙 쐐기돌이 보였다. 시작부터 끝까지 30·60·120 Hz로 표적·재·입술로 향하는 4,515개 경로에 새 배경이 끼어들지 않았다. 기존 FIT 검사 75,636회에서 숟가락 손목 최대 7.01°, 프레임 여유 0.198이다.

실제 에셋이 없는 별도 합성 뼈대에서 양방향 재생과 정리까지 10,320프레임을 실행했다. 비손 뼈의 모의 외곽 반경은 최대 0.2534 mm였다. 이는 모델의 실제 스키닝 정점 측정값과 구별한다.

## A가 확인할 Win64 Development 순서

```text
-ArenaNoonCheck -ArenaDinerProbe -UseFixedTimeStep -FPS=60 -windowed -ForceRes -ResX=1600 -ResY=900
```

1. 같은 조건에서 `-ArenaDinerSide`를 한 번 더 실행한다. CP02Supper·CP02Plea 정면과 측면에서 9.65초, 10.81~11.15초, 11.31초, 14.35초, 17.45초, 18.60초와 스킵 직후를 본다. 필름 0초 기준 60 Hz의 579, 649~669, 679, 861, 1047, 1116프레임이다. 기존 우측 가슴 x840~1015 y385~510, 좌측 x700~790 y430~500, 어깨 x700~1010 y290~360뿐 아니라 바뀐 구도의 실제 가슴·양무릎·왼 손목도 대조한다.
2. 비출시용 `-ArenaDinerProbe`에서만 10.79초와 14.05초를 지난 첫 프레임마다 양손의 `E_DINER_OUTLINE`을 남긴다. 참조 자세 역변환과 실제 컴포넌트 뼈로 계산한 비손 외곽 `nonhand_hull_mm` 1 mm 이하, CPU로 읽은 LOD0의 `cpu_vertices` 양수와 `tucked`, `max_wrist_mm`, 손목에서 255 mm를 벗어난 `over_255mm` 0을 확인한다. 이 한계는 이상치 탐지용이다. CPU 버퍼가 없는 쿠킹이면 경고와 0건을 남기며 실측 통과로 세지 않는다. 그 경우 Allow CPU Access가 가능한 팀 편집기 LOD0에서 재확인한다. 동기 읽기이므로 성능 측정 때에는 이 옵션을 빼야 한다.
3. 기본·성능 우선, 1920×1080과 2520×1080에서 같은 입력으로 원속·0.25배를 재생한다. 피부 관통·목선·손가락 모프·주전자·재·숟가락·소리·자막·광택과 끝난 뒤 남는 배우 유무를 확인한다. E-FALL을 같이 적용한 경우 마지막 조명·퇴장 카메라도 대조한다.

동일한 별도 사본에 E-ROOM·GUIDE·LODGING 검사·SCORE·FALL과 B 상인 변경을 더한 조합도 C++ 134종·Python 5건이 통과했다.

## 재현과 검사 범위

```sh
mkdir -p Saved
c++ -std=c++17 -Wall -Wextra -Werror -O2 -UNDEBUG Tests/cp03_e_diner_shell.cpp -o Saved/test-cp03_e_diner_shell
Saved/test-cp03_e_diner_shell
```

Windows x64 Clang C++17에서 위 검사를 실행했다. 고정 CP03 원본의 구형 관중석 검사에서 `gallerySeatAngle`을 찾지 못한다. 별도 사본에 [A-CP4](https://github.com/SKYRPG8957/BBAEBIUS/commit/da957cffad55ae5abc9f70e9c8762a48f1e100f9737a91d34405becd583ed09b)의 `Tests/noon_a_cp4.cpp`와 `Tests/stand_silhouette.cpp` 두 파일만 대입하고 `bash Scripts/test.sh`로 C++ 128종, Python 5건 통과를 확인했다. 그 두 파일은 제출에 포함하지 않았다. UE 5.9 빌드·PIE·패키지 실기 검토 대기.
