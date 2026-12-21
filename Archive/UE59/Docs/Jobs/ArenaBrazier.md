# U1 · 청동 화로와 받침대

## API와 통합 순서

1. `Sand::arenaBrazier(Mesh& m, bool large, bool farView)`는 돌바닥 중심을 원점으로
   한 화로 하나를 추가하고 `BrazierMount`를 반환한다. +X 정면, +Y 오른쪽, +Z 위, m 단위다.
   large=true는 대형, false는 72% 크기의 소형이다. 두 거리별 버퍼를 따로 준비한다.
2. UE 5.9 `Forum.inl`에서 출입문 옆 고정 소품을 배치할 때 원점과 회전을 정하고,
   m에서 cm로 한 번 변환한다. footRadius는 발의 바닥 접지 외접 반경이다.
   문짝과 통로를 피할 때는 손잡이까지 포함해 중심에서 대형 0.42 m, 소형 0.31 m
   이상 비워 둔다. `hinges[0]`은 −Y, `hinges[1]`은 +Y 쪽 고리 핀 중심이다.
3. 정적 메시와 같은 변환을 fire에 적용해 불과 조명의 중심으로 쓴다.
   대형은 불 z=0.782 m, 바닥 반경 0.359 m이며 소형은 각각 0.56304 m, 0.25848 m다.
   원근 교체 시 소켓과 접지점은 유지하고 섹션을 재생성하거나 인스턴스를 바꾼다.

## 참고 자료와 게임용 가정

- [영문 위키백과 기여자, Brazier](https://en.wikipedia.org/wiki/Brazier)의 다리 달린 금속 그릇과 숯,
  [Sacrificial tripod](https://en.wikipedia.org/wiki/Sacrificial_tripod)의 세발 받침과 델포이 고리 손잡이
  사례를 참고했다. 본문은 [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/)이다.
  그림은 개별 조건을 따르며 원문과 도판은 포함하지 않았다.
- `Forum.inl`의 바닥 기준을 사용했다. 합금 색, 파티나, 테, 핀 방향, 높이와 숯 배치,
  불 중심과 문 옆 여유는 게임용이다. 실제 유물을 그대로 복원하거나 연소를 계산하지 않는다.

## 독립 검증

저장소 루트에서 Saved 디렉터리를 준비하고 다음 순서로 실행한다.

```sh
c++ -std=c++17 -Wall -Wextra -Werror -pedantic -O2 Tests/arena_brazier.cpp -o Saved/arena_brazier
Saved/arena_brazier
bash Scripts/test.sh
```

- 대·소형의 두 거리 단계에서 모든 삼각형의 면적, 좌표와 법선의 유한성, 방향,
  접지하는 세 발, 외접 반경과 부피 중심의 지지 삼각형 내 여유를 검사했다.
  대형 기준 재 표면 z=660 mm, 숯 최고점 744 mm 미만, 테 상단 769 mm다.
  실제 메시 광선으로 재와 숯, 안쪽 벽, 양쪽 핀과 고리 구멍을 확인했다.
- 정면·측면·상부와 사선 렌더를 확인했다. 원거리 발의 다각형 분할을 조정해 접지 반경을
  일치시켰다. 한 개당 근거리 7,336개, 원거리 748개 삼각형으로 약 89.8% 줄었다.

독립 검사, AddressSanitizer·UndefinedBehaviorSanitizer 실행과 공통 회귀 검사를 통과했다.
UE 5.9 빌드와 PIE는 미검증이다. 균일 밀도의 겹친 부품을 더한 중심 추정이다.
실제 충돌체의 전도, 동적 고리, Niagara 불꽃과 조명, 통로 배치는 통합 후 확인한다.
