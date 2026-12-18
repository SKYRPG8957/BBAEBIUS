# 회피 동작과 보행 사이 자세 연결

FootTurn, EvadeMotion 다음에 적용한다. 회피 도중 재생하던 기존 Littoral41의 A_Minwoo_roll, A_Minwoo_dash를 유지하고 0.32초 고정 재생식을 제거했다. 시작 때 정한 동작과 Fighter::evadePhase()가 재생 위치를 결정한다. 사람이 자세를 낮추고 마지막에 발을 딛는 구간의 재생 속도를 조금 줄였다.

- 달리다가 회피하면 직전 달리기의 보폭 주기를 서서히 줄인다. 구르기는 105 ms, 옆·뒤 회피는 85 ms에 걸쳐 새 동작으로 넘어간다.
- 보행이나 대기로 돌아오면 구르기 140 ms, 옆·뒤 회피 115 ms 동안 원래 자세에서 마지막 접지까지 이어간다. 피격·공격으로 전환할 때는 해당 동작의 기존 전환 시간을 쓴다.
- [Epic의 애니메이션 블렌드 문서](https://dev.epicgames.com/documentation/unreal-engine/animation-blueprint-blend-nodes-in-unreal-engine)를 참고했다. FPerformer가 넘긴 두 재생 시점과 가중치를 기존 CastMotion 프록시가 평가한다. 회피 중 기존 GroundContact와 보행 캡처 보정은 비활성화되어 공중에서 발을 고정하지 않는다.

## 검증과 보류 조건

- Tests/evade_blend.cpp를 Zig C++17, -O2 -Wall -Wextra -Werror -UNDEBUG로 검사했다. 30·60·90·120·144 Hz에서 재생 위치가 증가하고, 동작 후반에도 피격되며, 정방향과 역방향 보행, 회피 연속 입력과 끝 자세가 정상 범위였다. Tests/noon_b01.cpp의 합성 얼굴과 Tests/noon_b01b.cpp의 부위 기준점도 통과했다.
- 실제 UE 5.9 영상은 이 사본에서 확인하지 않았다. 같은 카메라와 조명에서 대기 → 구르기, 달리기 → 옆 회피 → 재가속, 뒤 회피 중 피격을 앞·옆 시점과 0.25배속으로 비교한다. 발 미끄러짐, 어깨·방패의 바닥 관통, 상체 자세가 한 프레임에 바뀌거나 끝 자세가 얼어붙는 문제 중 하나라도 보이면 보류한다. 원본, 얼굴과 검수 영상은 공개 저장소에 포함하지 않는다.
