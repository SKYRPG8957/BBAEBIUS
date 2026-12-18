# CP03-E-ROOM · 침상 채광과 등잔 간격, 거래대 나뭇결

[#40 숙박과 상점](https://github.com/SKYRPG8957/BBAEBIUS/issues/40) · 고정 CP03 `47570963b30c`의 방 구조만 바꾼 독립 커밋. [숙박 시선](https://github.com/SKYRPG8957/BBAEBIUS/issues/40#issuecomment-7849942632)과 [상인 #36](https://github.com/SKYRPG8957/BBAEBIUS/issues/36#issuecomment-7849336847)은 각각 적용하면 된다.

## 방 구조와 실사용 경로

기존 팀의 `Shop::buildRoom`, `Gatework`, `Shop::Light`를 유지한다. 거래대 높이와 슬롯, 침구·문 위치, 충돌과 손의 좌표는 보존한다. 외부 자산이나 새 텍스처, 녹음, 추가 라이트가 없다. 기존 FArmoryScene의 Build에서 방과 두 광원 좌표를 바로 읽는다. 방을 다시 만들 때부터 적용된다.

|실측 기준|CP03|수정 후|
|---|---:|---:|
|베개 주변 9곳에서 창 8칸 × 높이 5곳으로 쏜 첫 충돌이 창인 경우|0/360|354/360|
|등잔 광원 중심에서 가장 가까운 삼각형까지 거리|7.74 / 7.75 cm|29.25 / 30.28 cm|
|반경 18 cm 발광부와 겹친 삼각형 수|736|0|
|거래대 높이에서 검사된 나뭇결 삼각형|1,314|780|
|방 전체 삼각형 수|43,232|42,590|

창턱이 벽에서 튀어나온 길이를 11.4 cm에서 3 cm로 줄이고 창틀을 앞으로 맞췄다. 6개 광선은 여전히 가장자리에서 가려진다. 등잔 자체와 심지는 그대로 두고 실제 광원 중심을 그릇에서 띄웠다. 심지 밝은 끝을 따뜻한 색으로 낮췄다. 문 긁힘의 밀도와 대비를 줄였다. 거래대 여섯 장은 손으로 문질러진 부분과 옹이 주변에 결을 달리했다. 후속 침구·소품 색을 결정하는 난수 순서를 보존했다.

## 검수

베개·문고리·창구 첫 충돌 거리도 각각 1.184 / 0.611 / 2.391 m였다. 거래대 수평 결의 법선이 모두 위를 향하고 접힌 삼각형이 없었다. 로컬에서 방의 실제 삼각형을 입실·눕기·밤·기상·출정·양 등잔·거래대 구도로 투영해 확인했다. 광원과 표면 간격은 UE 노출·반사 실측을 대신하지 못한다.

A·B는 UE 5.9 Development에서 `-ArenaNoonCheck -UseFixedTimeStep -FPS=60 -windowed -ForceRes -ResX=1600 -ResY=900` N110·132·164를 촬영한다. [B 1,136프레임](https://github.com/SKYRPG8957/BBAEBIUS/issues/41#issuecomment-7848906690)의 N54 직전 입실, N722·823·915·1065·1110을 확인한다. N965 Enter를 누르지 않은 경우도 따로 재생해 천장과 아침 창을 본다. 동일한 입력으로 기본·성능 우선, 정속·¼속, 1920×1080과 2520×1080에서 등잔의 흰점과 떨림, 베개와 금속 반사, 상인 소매 가림과 진열대의 물결무늬를 비교한다.

숙소·식사 후속·사망·전투곡과 B #36을 모두 반영한 별도 사본에서 C++ 132종·Python 5건을 통과했다. A가 [가격 글자](https://github.com/SKYRPG8957/BBAEBIUS/issues/26#issuecomment-7849995411)를 수정 중인 ArmoryCaption과 거래 장면에는 변경이 없다.

## 재현과 검사 범위

```sh
mkdir -p Saved
c++ -std=c++17 -Wall -Wextra -Werror -O2 -UNDEBUG Tests/cp03_e_room.cpp -o Saved/test-cp03_e_room
Saved/test-cp03_e_room
```

Windows x64 Clang C++17에서 위 검사를 실행했다. 고정 CP03 원본의 구형 관중석 검사에서 `gallerySeatAngle`을 찾지 못한다. 별도 사본에 [A-CP4](https://github.com/SKYRPG8957/BBAEBIUS/commit/da957cffad55ae5abc9f70e9c8762a48f1e100f9737a91d34405becd583ed09b)의 `Tests/noon_a_cp4.cpp`와 `Tests/stand_silhouette.cpp` 두 파일만 대입하고 `bash Scripts/test.sh`로 C++ 126종, Python 5건 통과를 확인했다. 그 두 파일은 제출에 포함하지 않았다. UE 5.9 빌드·PIE·패키지 실기 검토 대기.
