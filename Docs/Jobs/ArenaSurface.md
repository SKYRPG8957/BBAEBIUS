# D1 · 경기장 모래 상태

`Source/BBAEBIUS/ArenaSurface.h`의 `Sand::ArenaSurface`를 경기장 하나당 한 번 생성한다.
지름 240m 원의 중심이 (0, 0)이고 좌표 단위는 m다. 반지름 120m를 포함한다.
범위 밖과 비유한 좌표는 기록을 무시하고 마른 평지 값을 돌려준다.
0.5m 간격 481×481개 노드에 3,701,776바이트를 한 번 할당한다. 접촉 이력은 쌓이지 않는다.

## 통합 순서

1. `Duel.h`의 전장 초기화 시 두 전투원이 공유할 격자를 준비한다. 새 경기장은 새 인스턴스로 시작한다.
   복사할 수 없으므로 Game 복사가 필요한 경로에서는 외부 소유자가 참조를 전달한다.
2. `Game::tick`에서 `climate.update` 직후 프레임당 한 번 `advance(dt, climate.rain, climate.snow)`를 호출한다.
   dt는 초 단위로 0 초과 1 이하이며 긴 구간은 나눠 전달한다. 범위 밖 dt와 비유한 입력은 무시한다.
   강도는 0~1로 제한한다. 0.1초마다 그 시점의 강도로 전체 격자를 갱신한다.
   움푹 팬 곳은 물이 더 모이고 천천히 마른다. 눈 강도 0.34 초과에서 얼고 해빙수는 다시 마른다.
3. 이동 전 각 전투원의 `sample(p.x,p.y)`에서 얻은 `traction`(0.28~1)을
   가속·제동에 쓰는 기존 전역 water/ice 계수 자리에 한 번만 적용한다.
   이동 후 실제 착지 이벤트마다 `stamp(x,y,ArenaSurface::Contact::Foot)` 또는
   `Contact::Hoof`를 한 번 호출한다. 발이 붙어 있는 동안 매 프레임 찍지 않는다.
4. `Forum.inl`의 지면 표현이나 모래 효과에서 같은 위치를 조회한다.
   `water`, `ice`는 0~1 비율이고 `footMm`, `hoofMm`은 각각 최대 10, 20mm의 눌림이다.
   `depthMm()`은 두 깊이의 합이다. 기록과 조회 모두 이웃 네 점에 쌍선형 가중치를 쓴다.
   세밀한 신발 무늬와 발굽 윤곽은 별도 데칼이 필요하다.

## 확인

```sh
mkdir -p Saved
c++ -std=c++17 -Wall -Wextra -Werror -O2 Tests/arena_surface.cpp -o Saved/arena_surface
Saved/arena_surface
bash Scripts/test.sh
```

독립 검사와 기존 회귀 검사 통과. 경계·보간, 반복 접촉과 4 MiB 상한, 건조·결빙·해빙·퇴색,
동일한 시간에 접촉과 날씨를 전환한 30·60·120Hz 결과를 확인했다.
공통 호출부 연결과 에셋 변경은 없다. UE 5.9 빌드·PIE, 실제 발 접지와 격자 갱신 비용은 미검증이다.
