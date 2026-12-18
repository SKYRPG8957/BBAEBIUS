# 보행 중 3인칭 방향 전환

CP03 47570963b30c의 Game::update에서 Alt와 D를 함께 누르면 직전 얼굴의 오른쪽을 매 물리 단계의 목표 방향으로 삼았다. 90 Hz에서는 초당 90번 직각으로 돌 수 있었다. Alt 없이 A와 D를 바꾸어도 한 번에 180도가 바뀌었다.

이제 FootTurn이 Alt를 누른 동안 입력 좌표계를 보존한다. 이미 움직일 때는 직전 이동 기준, 서 있을 때는 인물의 정면이 기준이다. 카메라를 자유롭게 돌려도 D를 계속 누르면 같은 방향으로 이동한다. 몸은 달리는 속도와 다리 상태, 피로, 직전 충격에 따라 가속하고 회전을 멈춘다. 반대 방향을 누르면 제동한 뒤 새 방향으로 힘을 싣는다. 손을 떼면 남은 각속도가 줄어든다. 기마·공격·방어·회피·경직·1인칭은 이 회전의 영향을 받지 않는다.

[Epic Lyra의 이동 애니메이션](https://dev.epicgames.com/documentation/unreal-engine/animation-in-lyra-sample-game-in-unreal-engine)과 [Pose Warping](https://dev.epicgames.com/documentation/unreal-engine/pose-warping-in-unreal-engine)의 이동 방향·속도 분리 원칙을 참고했다. 기존 Portrait24 보행, CastMotion의 StrideWarp와 접지 계산이 실제 변위를 계속 읽는다.

## 확인

- Tests/foot_turn.cpp를 Zig C++17, -O2 -Wall -Wextra -Werror -UNDEBUG로 빌드해 통과했다. 맑은 날 전력질주 중 반대 입력부터 목표 방향과의 내적 0.995까지 30·60·90·120·144 Hz에서 0.389~0.400초, 기존 방향의 추가 이동 0.612~0.626 m였다. Alt 전환, 좌우 연타, 방향각 경계, 급정지, 경직, 1인칭, 회피도 검사한다.
- Tests/player_view.cpp와 Tests/noon_c01.cpp를 별도로 통과했다. C01은 합성 보행 입력을 사용했다.
- UE 5.9 화면과 전체 회귀는 이 사본에서 확인하지 않았다. 실제 경기장 같은 위치에서 Alt+D를 2초 유지하고 마우스를 돌린 뒤 A 전환, WASD 연타, 손 떼기를 앞·옆 시점에서 확인한다. 신발이 바닥을 가로질러 미끄러지거나 상체가 한 프레임에 뒤집히면 보류한다.
