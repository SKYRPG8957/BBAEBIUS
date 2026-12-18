# S2 · 발가락을 감싸는 군화

## API와 통합 순서

1. UE 5.9의 `Armory.inl`에서 `FPerformer::Equip`의 민우 신발 생성 루프 안에
   `M.size=0; Sand::caliga(M, FootSocket==FName("foot_l"));`을 사용한다.
   `caliga(Mesh&, bool left)`는 기존 내용을 보존하고 한 발을 추가한다.
   왼발은 새 정점만 Y축으로 반사하며 법선과 감김도 반전한다.
2. 원점은 발목 소켓, +X는 발끝, +Y는 오른쪽, +Z는 위이며 단위는 m다.
   `ForgePiece`에서 cm로 한 번 변환하고 foot_l 또는 foot_r에 붙인다.
   발목이 분리되면 기존 장비 분리 경로를 따른다.
3. 선택적으로 한 발만 담은 버퍼에 `Sand::caligaRoll(const Mesh&, float radians)`을 호출한다.
   결과 `SoleRoll`의 pitch는 −0.6~0.8 rad이며 양수일 때 뒤꿈치가 들린다.
   `place(V)`는 발볼 (0.0925, 0, −0.113) m을 지나는 Y축으로 회전한 후 최저 정점이
   z=−0.113 m에 닿도록 lift m를 더한다. 원본 정점은 바뀌지 않는다.
   지면 IK가 필요할 때 원점과 축의 변환을 발 본 목표에 적용한다. 기존 피치에 중복 적용하지 않는다.
   기마 중에는 접지 보정을 끄고 발볼을 등자 기준점으로 쓴다.

## 참고 자료와 게임용 가정

- [영문 위키백과 기여자, Caligae](https://en.wikipedia.org/wiki/Caligae)의 두꺼운 밑창과 철제 징, 뚫린 가죽 갑피와 발목 고정 방식을 참고했다.
  본문은 [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/)이고 그림은 각각의 이용 조건이 있다.
  구조에 관한 사실만 참고했으며 문장, 도판, 메시를 가져오지 않았다.
- 좌표는 작업표 및 `Armory.inl`의 기존 신발 접지면을 기준으로 정했다. 앞코 덮개,
  3층 밑창, 아치와 앞코 굴림, 끈 색, 통풍구 배치는 게임용이다.
  `CastMotion.cpp`의 착석 발 회전 −0.36 rad를 시험에 포함했다.
  공개 코드에서 등자 내폭을 확인할 수 없어 140 mm를 시험 조건으로 가정했다.

## 독립 검증

저장소 루트에서 Saved 디렉터리를 준비하고 다음 순서로 실행한다.

```sh
c++ -std=c++17 -Wall -Wextra -Werror -pedantic -O2 Tests/caliga.cpp -o Saved/caliga
Saved/caliga
bash Scripts/test.sh
```

- 양발 각각 7,948개 삼각형의 좌표, 법선, 감김, 면적과 좌우 대칭, 반전 시 기존 버퍼 보존을 확인했다.
  뒤꿈치 x=−80 mm, 엄지 x=215 mm, 폭 125 mm다. 양발의 엄지 쪽 변위가 안쪽으로 20 mm를 넘는다.
  뒤꿈치와 앞꿈치의 징 끝이 z=−113 mm에 닿고 지정 발볼 접점과 일치한다.
  시험용 등자에서 좌우 여유는 각각 최소 7.5 mm다.
- 발마다 161개 피치에서 최저점, 바닥 관통 여부, 접촉점 전진과 높이 변화를 확인했다.
  광선으로 앞코와 뒤꿈치에 실제 구멍이 있는지 확인했다.
  정면·측면·위·밑면과 밑창 굴림을 렌더링한 뒤 앞코 끝 단면을 막고 양발을 함께 확인했다.

독립 검사, AddressSanitizer·UndefinedBehaviorSanitizer 실행과 공통 회귀 검사를 통과했다.
UE 5.9 빌드와 PIE는 미검증이다. 원본 발과의 겹침, 실물 등자 여유, 경사면과 발가락 관절의
변형은 확인하지 못했다. 굴림 보정은 평지의 강체 모델에 한정한다.
