# V2 · 검투사 출입문

## API와 통합 순서

1. `Sand::ParadeDoor door;`에 `Sand::paradeDoor(door)`를 한 번 호출한다.
   각 leaf의 planks(목재), bands(쇠테·회전 슬리브와 장식), handle(고리와 핀),
   hinges(고정 축과 칼라)는 분리된 닫힌 자세 메시다. 다시 생성하면 이 버퍼만 비운다.
   바닥 중앙이 원점이고 +X가 경기장, left가 −Y, right가 +Y, +Z가 위다. 단위는 m다.
2. `Forum.inl`에서 통로의 안쪽을 향해 +X를 정렬한다. 각 문짝의 pivot을 회전 중심으로
   지정한 후 축은 고정한다. `Sand::paradeSwing(leaf, opening)`의 opening은 0~1이다.
   유한 범위 밖은 제한하고 NaN과 무한대는 닫힌 상태로 처리한다.
   부드러운 3차 보간으로 뒤쪽(−X)으로 최대 90도 열린다.
3. point(p)는 닫힌 위치를, rotate(v)는 방향을 바꾼다. point(leaf.ring)이 손잡이 중심이다.
   `pose.append(target, source)`는 위치와 법선을 변환해서 추가한다. 원본과 대상은 분리하고
   누적 회전하지 않는다. UE 5.9에서는 cm 변환 후 동일한 상대 회전을 부모에 적용해
   세 부품을 함께 움직인다. 월드 변환을 중복 적용하지 않는다.

## 참고 자료와 게임용 가정

- [영문 위키백과 기여자, Door](https://en.wikipedia.org/wiki/Door)의 고대 양개문·축과 금속 띠,
  [Pantheon, Rome](https://en.wikipedia.org/wiki/Pantheon,_Rome)의 대형 청동문 사례를 참고했다.
  본문은 [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/)이며 그림은 별도 조건이다.
  구조에 관한 사실만 참고했고 원문과 사진을 옮기지 않았다.
- 폭 5.2 m와 바닥부터 상단 5.8 m는 작업표 수치다. 11장씩의 판재, 태양 문양과 목리,
  5개 보강 띠, 3축 지지, 측면 배치와 보간 곡선은 창작이다. `Stable.inl`은 말 자체의
  충돌을 끄므로 기마 통과에 필요한 폭 2 m는 보수적인 시험용 가정이다.

## 독립 검증

저장소 루트에서 Saved 디렉터리를 준비하고 다음 순서로 실행한다.

```sh
c++ -std=c++17 -Wall -Wextra -Werror -pedantic -O2 Tests/parade_door.cpp -o Saved/parade_door
Saved/parade_door
bash Scripts/test.sh
```

- 두 짝 합계 14,468개 삼각형의 치수, 면적, 법선, 감김과 유한성을 확인했다.
  0→1→0 총 201자세에서 지면 여유 24 mm, 고정 축, 고리 위치와 좌우 대칭,
  양쪽 최소 간격의 연속성과 복귀를 확인했다. 전 정점의 회전 반경으로 표본 사이에도
  중앙면을 침범하지 않음을 검사했다.
- 닫힌 틈은 20 mm, 60% 개방 시 2.4773 m, 완전히 열면 4.7800 m다.
  닫힘·반열림·완전 열림의 정면, 뒷면과 측면을 렌더링하고 패널 몰딩을 다듬었다.

독립 검사, AddressSanitizer·UndefinedBehaviorSanitizer 실행과 공통 회귀 검사를 통과했다.
UE 5.9 빌드와 PIE는 미검증이다. 문틀 뒤 회전 공간과 양옆의 추가 여유, 말과 기수의
실제 애니메이션 궤적, 문짝 충돌체와 열림 트리거는 통합 시 확인한다.
