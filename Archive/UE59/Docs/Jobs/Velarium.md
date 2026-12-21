# V1 · 관중석 차양과 장력

## API와 통합 순서

1. `Sand::velarium(m, panel, sector, clock, wind, rain)`은 `Sand::Mesh&`에 한 칸을 추가하고
   `VelariumPanel&`을 갱신한다. sector는 0~21, 시간은 초, 바람은 −1~1, 강우는 0~1이다.
   범위를 넘는 강도는 제한하고, 잘못된 번호나 유한하지 않은 입력은 false로 거절한다.
2. 경기장 중심 기준 m 단위, +X에서 +Y 방향 순서다. 한 프레임에 m.size를 한 번 비우고
   같은 시각과 날씨로 22칸을 차례로 만든다. `panel.edge(false/true, row)`는 시작/끝 경계의
   0~14행, `anchor(false/true, bay)`는 안/바깥쪽의 0~4번 고정점이다.
   `cloth[row][column]`의 열은 0~32다. 유효 범위를 지킨다.
3. `VelariumPanel::index(sector,row,column)`는 인접 칸이 공유하는 논리 정점 번호다.
   실제 버퍼는 비인덱스 삼각형이다. `ArenaMode.cpp`의 standards 갱신 옆에서 Clock과
   `G.climate.rain`, 별도 연출 풍량을 전달한다. 전투원의 wind는 사용하지 않는다.
   전용 섹션에 Upload의 cm 환산 및 감김 반전을 한 번 적용하고 이후 같은 순서로 갱신한다.
   시간 주기는 40π초다. 가시 구간별 갱신은 인접 칸의 시간 차로 틈이 생기지 않게 한다.

## 참고 자료와 게임용 가정

- [브리태니커 편집진, Colosseum](https://www.britannica.com/topic/Colosseum)과
  [영문 위키백과 기여자, Velarium](https://en.wikipedia.org/wiki/Velarium)에서
  관중을 가리는 천과 돛대 지지 방식을 참고했다. 브리태니커 본문·이미지는 권리자에게
  권리가 있으며 위키백과 본문은 [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/)이다.
  사실만 참고하고 글과 도판을 옮기지 않았다.
- 반경 136~166 m와 22칸은 작업표 규격이다. 각 칸을 4폭으로 나눴다.
  고정 높이 20.4/24.9 m, 천 간격 18 mm, 밧줄·금속 고정구와 자수,
  풍압과 빗물 하중은 게임용 연출이다. 실제 장력이나 유체 계산은 포함하지 않는다.

## 독립 검증

저장소 루트에서 Saved 디렉터리를 준비하고 다음 순서로 실행한다.

```sh
c++ -std=c++17 -Wall -Wextra -Werror -pedantic -O2 Tests/velarium.cpp -o Saved/velarium
Saved/velarium
bash Scripts/test.sh
```

- 15개 기상·시각 조합에서 전 삼각형의 유한 좌표, 법선, 감김, 비퇴화와 반경을 확인했다.
  마지막과 첫 칸을 포함한 22개 이음새가 일치했고, 고정점의 이동은 0이었다.
  무풍·건조 대비 천의 변위는 −0.96~+0.42 m 안에 들었다. 중복 호출과 잘못된 입력도 확인했다.
- 근접·측면·상공에서 개별 칸과 전체 고리를 렌더링했다. 계단처럼 보이던 자수를
  삼각형 내에서 잘라 연결했다. 한 칸 5,456개, 22칸 120,032개 삼각형이다.
  기상과 무관하게 논리 번호, 정점 수, 색과 천의 출력 순서가 일정하다.

독립 검사, AddressSanitizer·UndefinedBehaviorSanitizer 실행과 공통 회귀 검사를 통과했다.
UE 5.9 빌드와 PIE는 미검증이다. `Forum.inl`의 계단 중심 반경은 123~131.14 m여서
차양은 그 바깥이다. 실제 시간대별 좌석 그림자, 지지 구조, 양면 재질, 드로 콜과 GPU 비용은
통합 시 확인한다. 사양을 임의로 안쪽으로 옮기지 않았다.
