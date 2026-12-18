# T2 · 황제석과 귀빈 의자

## API와 통합 순서

1. `Sand::HonorSeat honorBox(Mesh& m, bool royal, bool farView)`는 바닥 원점 기준
   의자 하나를 m에 추가한다. royal=true는 황제석, false는 귀빈석이다. +X는 착석 시선,
   +Y는 오른쪽, +Z는 위이며 단위는 m다. 근·원거리 버퍼를 따로 만들어 교체한다.
2. `Forum.inl`의 귀빈 단상에 정적 인스턴스로 놓을 때 +X를 경기장으로 돌리고 100배로 cm 환산한다.
   좌우 중심 간격 0.84 m, 6개면 y=(번호−2.5)×0.84 m (0~5)다.
   앞뒤 점유는 x=−0.426~+0.279 m 이내다. 일반 계단 위에 자동 배치하지 않는다.
3. 반환된 pelvis=(0,0,0.56)은 패드 위 100 mm의 골반 본 목표다. leftElbow,
   rightElbow는 좌우 팔걸이 위의 팔꿈치 접점이다. 의자와 같은 월드 변환을 적용한다.
   `FrontRow.inl`의 기립 관중과 겹치지 않도록 착석 전용 슬롯에서만 목표를 사용한다.
   `CastMotion.cpp`의 기마용 Seat 포즈와는 별도로 착석 포즈를 준비한다.

## 참고 자료와 게임용 가정

- [영문 위키백과 기여자, Ancient furniture](https://en.wikipedia.org/wiki/Ancient_furniture)의 로마 solium의 팔걸이, 등받이와 선반 가공한 다리 유형에 관한 설명을 참고했다.
  본문은 [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/)이고 그림은 각각의 이용 조건이 있다.
  구조에 관한 사실만 참고했으며 문장, 도판, 메시를 가져오지 않았다.
- `Gallery.inl`의 관중 비례와 `Forum.inl`의 단차를 참고했다. 시트 높이와 간격,
  대각 격자, 자주색 직물, 금속 아치·장식, 골반 오프셋은 게임용 설계다.
  유물 치수나 실제 착석 모션을 복원한 값은 아니다.

## 독립 검증

저장소 루트에서 Saved 디렉터리를 준비하고 다음 순서로 실행한다.

```sh
c++ -std=c++17 -Wall -Wextra -Werror -pedantic -O2 Tests/honor_box.cpp -o Saved/honor_box
Saved/honor_box
bash Scripts/test.sh
```

- 각 사양에서 전 삼각형의 유한 좌표, 면적, 감김, 단위 법선, 네 다리 접지와
  너비를 검사했다. 골반에서 시트까지 광선으로 앉는 높이 460 mm를 확인했다.
  팔걸이 상단은 726 mm, 안쪽 간격은 귀빈 556 mm, 황제 594 mm다.
  x=290 mm부터 폭 440 mm, 높이 660 mm의 무릎 앞 공간을 확보했다.
- 6석 실측 폭은 귀빈 4.942 m, 황제 4.980 m다. 삼각형은 귀빈 8,532→780개,
  황제 9,860→956개로 두 경우 모두 90% 이상 줄었다. 앞뒤 관통 광선으로 격자 개구와
  실재하는 살을 확인하고 시트 높이의 기울기 변화를 측정했다.
  정면·측면·사선과 원거리 6석을 렌더링해 금속 띠의 겹침과 시트 주름을 수정했다.

독립 검사, AddressSanitizer·UndefinedBehaviorSanitizer 실행과 공통 회귀 검사를 통과했다.
UE 5.9 빌드와 PIE는 미검증이다. 실제 골반·팔꿈치 IK, 관중 의상 관통,
충돌과 LOD 전환 거리, 단상 주변 시야는 엔진에서 확인해야 한다.
