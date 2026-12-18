# A · 상대가 자기 팔에 걸리는 실기 검사

`FArenaRuntime::TestTrips`에서 `ArenaFootTripCheck`와 `ArenaRivalTripCheck` 양쪽 옵션을 받아들인다. 개발판에서 두 옵션은 각각 따로 실행한다. 두 검사 모두 기존 발 궤적, 충돌 형상, 속도와 낙상 판정을 그대로 사용한다.

- `-ArenaRivalTripCheck -UseFixedTimeStep -FPS=60`은 일반전 1·4레벨의 모래에서 상대가 자기 팔을 밟는 상황을 검사한다. 40프레임에 상대 팔에 두 차례 같은 타격을 적용하고 실제 팔이 굴러 멈춘 위치에 맞춰 175프레임에 두 사람의 출발 위치를 잡는다. 205프레임에 상대의 이동 억제만 해제한다. 이동키는 계속 0이며, 이동 속도와 방향은 평소 적의 추격 로직에서 결정한다.
- `ARENA_TRIP`에서 walker와 owner가 같고 0보다 커야 한다. `ARENA_RIVAL_TRIP`의 first, rose, chase가 순서대로 증가해야 통과한다. 1회 낙상, 기상 후 앞쪽으로 다시 10 cm 넘게 추격, 같은 물체가 발에 걸린 뒤 0.8 cm 넘게 이동, 추가 피격 없음이 조건이다. 대표 프레임과 `ARENA_TRIP_END failures=0`을 확인한다.
- 별도 `-ArenaFootTripCheck`에서는 자기 팔이 떨어진 방향으로 달리고 다른 사람의 팔은 옆으로 가로지른다. 이전 실기에서 모래 위 자기 팔을 옆으로 가로지를 때 267프레임의 뒤로 뻗은 발에 걸렸다. 충격량 2.931, 균형 손실 0.5349의 짧은 휘청임이었으며 기존 낙상 기준 0.60은 유지했다. `ARENA_TRIP_GAIT`에 접촉 순간 몸이 물체보다 앞선 거리와 속도를 추가했다.

독립 검사 `c++ -std=c++17 -Wall -Wextra -Werror -O2 -UNDEBUG Tests/lead_rival_trip_check.cpp -o rivaltrip`를 실행했다. 바닥에 놓인 물체 위치만 주고 발과 충격을 넣지 않았다. 실제 AI의 96개 접근 동선에서 몸 중심의 최대 오차 8.55 cm, 물체가 없을 때 두 번 모두 출발 보류, 모든 경우에 접촉 없이 통과 판정을 얻을 수 없음을 확인했다. 실제 발과 Chaos의 상호작용은 UE 장면에서 확인한다.
