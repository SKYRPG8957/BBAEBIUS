# 이동 공격과 접촉 분류

실제 스윕 직전에 공격자 자세에서 슬라이딩과 공중 상태를 전달한다. 다리를 실제로 맞힌 슬라이딩만 하단 쓸기로 분류한다. 명중 위치나 공격력을 덮어쓰지 않는다.

`python -B Tests/noon_a_travel_route.py`로 입력 경계를 확인하고, `-ArenaFootActionCheck`와 `-ArenaStepMiss` 대조군으로 최종 접촉을 검증한다.
