# A · 무기 높이 검증

실제 검 손잡이에 붙은 메시의 변환으로 검 끝을 계산한다. 방패 지점은 매 프레임 손에 든 방패의 충돌 형상 전체를 월드 공간에서 검사한다. 모래와의 틈은 검은 m, 방패는 cm다. 빗속에서는 달릴 때도 접지력이 낮으므로 타격 시점에 맞는 시작 거리를 별도로 지정한다. 이동 거리나 타격 판정을 바꾸지 않는다.

`-ArenaFootActionCheck -UseFixedTimeStep -FPS=60` 정면과 `-ArenaStepGrip` 반대편을 대조한다. `-ArenaStepMiss`는 똑같은 입력을 2.6m 떨어진 곳에서 실행하는 빗나감 대조군이다. 두 로그를 `python -B Tests/noon_a_edge_replay.py 기본로그 원거리로그`로 검사한다.
